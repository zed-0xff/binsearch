#pragma once
// ripgrep/gitignore-style glob filters for the file names found while walking directories (-g/--glob).
//
// Semantics (same as ripgrep's -g):
//  * "!GLOB" excludes matching files AND directories (excluded directories are not entered).
//  * if at least one positive glob is given, a file must match one of them to be read;
//    directories are never filtered out by positive globs (we still recurse everywhere).
//  * when several globs match, the last one wins.
//  * a glob without '/' matches the base name at any depth; a glob with a '/' (other than a trailing
//    one) is anchored at the searched directory and matched against the relative path.
//  * a trailing '/' makes the glob match directories only.
//  * supported syntax: * ? [abc] [!a-z] ** {a,b} and backslash escapes.
#include <string>
#include <vector>

#include <string.h>

struct Glob {
    std::string pattern;
    bool negate = false;
    bool dir_only = false;
    bool anchored = false;
};

class GlobSet {
public:
    // Parse and add one -g argument (brace alternatives are expanded into several globs).
    void add(const std::string& arg) {
        std::string p = arg;
        bool negate = false;
        if( !p.empty() && p[0] == '!' ){
            negate = true;
            p.erase(0, 1);
        }
        bool dir_only = false;
        if( p.size() > 1 && p.back() == '/' ){
            dir_only = true;
            p.pop_back();
        }
        bool anchored = false;
        if( !p.empty() && p[0] == '/' ){
            anchored = true;
            p.erase(0, 1);
        } else if( p.find('/') != std::string::npos ){
            anchored = true;
        }
        std::vector<std::string> alts;
        expand_braces(p, alts);
        for( const std::string& a : alts ){
            Glob g;
            g.pattern = a;
            g.negate = negate;
            g.dir_only = dir_only;
            g.anchored = anchored;
            m_globs.push_back(g);
            if( !negate ) m_has_positive = true;
        }
    }

    bool empty() const { return m_globs.empty(); }

    // rel: path relative to the searched directory, name: its last component
    bool allowed(const std::string& rel, const std::string& name, bool is_dir) const {
        for( size_t i = m_globs.size(); i-- > 0; ){
            const Glob& g = m_globs[i];
            if( g.dir_only && !is_dir ) continue;
            if( match(g.pattern.c_str(), (g.anchored ? rel : name).c_str()) ){
                return !g.negate;
            }
        }
        return is_dir || !m_has_positive;
    }

private:
    std::vector<Glob> m_globs;
    bool m_has_positive = false;

    static void expand_braces(const std::string& p, std::vector<std::string>& out) {
        size_t open = std::string::npos;
        for( size_t i = 0; i < p.size(); i++ ){
            if( p[i] == '\\' ){ i++; continue; }
            if( p[i] == '{' ){ open = i; break; }
        }
        if( open == std::string::npos ){
            out.push_back(p);
            return;
        }
        int depth = 0;
        size_t close = std::string::npos;
        std::vector<size_t> commas;
        for( size_t i = open; i < p.size(); i++ ){
            if( p[i] == '\\' ){ i++; continue; }
            if( p[i] == '{' ) depth++;
            else if( p[i] == '}' && --depth == 0 ){ close = i; break; }
            else if( p[i] == ',' && depth == 1 ) commas.push_back(i);
        }
        if( close == std::string::npos ){ // unbalanced: treat literally
            out.push_back(p);
            return;
        }
        std::string head = p.substr(0, open), tail = p.substr(close + 1);
        size_t start = open + 1;
        commas.push_back(close);
        for( size_t c : commas ){
            expand_braces(head + p.substr(start, c - start) + tail, out);
            start = c + 1;
        }
    }

    static bool match(const char* p, const char* s) { return match(p, p, s); }

    // begin: start of the whole pattern (to recognize "**/" at a path-segment start)
    static bool match(const char* begin, const char* p, const char* s) {
        while( *p ){
            switch( *p ){
            case '*': {
                if( p[1] == '*' ){
                    const char* q = p + 2;
                    // "**/" (zero or more directories) when at the start or right after a '/'
                    bool seg_start = (p == begin || p[-1] == '/');
                    if( *q == '/' && seg_start ){
                        q++;
                        if( match(begin, q, s) ) return true;
                        for( const char* t = s; *t; t++ ){
                            if( *t == '/' && match(begin, q, t + 1) ) return true;
                        }
                        return false;
                    }
                    if( *q == '\0' ) return true; // trailing "**" matches everything
                    for( const char* t = s; ; t++ ){ // "**" elsewhere: any string including '/'
                        if( match(begin, q, t) ) return true;
                        if( !*t ) return false;
                    }
                }
                const char* q = p + 1;
                for( const char* t = s; ; t++ ){
                    if( match(begin, q, t) ) return true;
                    if( !*t || *t == '/' ) return false;
                }
            }
            case '?':
                if( !*s || *s == '/' ) return false;
                p++; s++;
                break;
            case '[': {
                const char* q = p + 1;
                bool neg = false;
                if( *q == '!' || *q == '^' ){ neg = true; q++; }
                bool matched = false, first = true, closed = false;
                while( *q ){
                    if( *q == ']' && !first ){ closed = true; break; }
                    first = false;
                    unsigned char lo = *q, hi = lo;
                    if( *q == '\\' && q[1] ){ q++; lo = hi = *q; }
                    q++;
                    if( *q == '-' && q[1] && q[1] != ']' ){
                        q++;
                        hi = *q;
                        if( *q == '\\' && q[1] ){ q++; hi = *q; }
                        q++;
                    }
                    if( *s && (unsigned char)*s >= lo && (unsigned char)*s <= hi ) matched = true;
                }
                if( !closed ){ // no closing ']': literal '['
                    if( *s != '[' ) return false;
                    p++; s++;
                    break;
                }
                if( !*s || *s == '/' || matched == neg ) return false;
                p = q + 1; s++;
                break;
            }
            case '\\':
                if( p[1] ) p++;
                // fallthrough
            default:
                if( *p != *s ) return false;
                p++; s++;
                break;
            }
        }
        return *s == '\0';
    }
};
