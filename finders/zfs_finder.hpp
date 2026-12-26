typedef unsigned long long     u_longlong_t;

#define      B_FALSE 0
#define      B_TRUE 1
#define      boolean_t bool
#define      TRUE 1
#define      FALSE 0

// XXX silent asserts
#define ASSERT(x)       ((void) sizeof ((uintptr_t)(x)))
#define ASSERT3S(x, y, z)                       \
    ((void) sizeof ((uintptr_t)(x)), (void) sizeof ((uintptr_t)(z)))

// openzfs/include/sys/zio.h
enum zio_checksum {
    ZIO_CHECKSUM_INHERIT = 0,
    ZIO_CHECKSUM_ON,
    ZIO_CHECKSUM_OFF,
    ZIO_CHECKSUM_LABEL,
    ZIO_CHECKSUM_GANG_HEADER,
    ZIO_CHECKSUM_ZILOG,
    ZIO_CHECKSUM_FLETCHER_2,
    ZIO_CHECKSUM_FLETCHER_4,
    ZIO_CHECKSUM_SHA256,
    ZIO_CHECKSUM_ZILOG2,
    ZIO_CHECKSUM_NOPARITY,
    ZIO_CHECKSUM_SHA512,
    ZIO_CHECKSUM_SKEIN,
    ZIO_CHECKSUM_EDONR,
    ZIO_CHECKSUM_BLAKE3,
    ZIO_CHECKSUM_FUNCTIONS
};

// openzfs/include/sys/zio_compress.h
enum zio_compress {
    ZIO_COMPRESS_INHERIT = 0,
    ZIO_COMPRESS_ON,
    ZIO_COMPRESS_OFF,
    ZIO_COMPRESS_LZJB,
    ZIO_COMPRESS_EMPTY,
    ZIO_COMPRESS_GZIP_1,
    ZIO_COMPRESS_GZIP_2,
    ZIO_COMPRESS_GZIP_3,
    ZIO_COMPRESS_GZIP_4,
    ZIO_COMPRESS_GZIP_5,
    ZIO_COMPRESS_GZIP_6,
    ZIO_COMPRESS_GZIP_7,
    ZIO_COMPRESS_GZIP_8,
    ZIO_COMPRESS_GZIP_9,
    ZIO_COMPRESS_ZLE,
    ZIO_COMPRESS_LZ4,
    ZIO_COMPRESS_ZSTD,
    ZIO_COMPRESS_FUNCTIONS
};

typedef enum dmu_object_type {
	DMU_OT_NONE,
	/* general: */
	DMU_OT_OBJECT_DIRECTORY,	/* ZAP */
	DMU_OT_OBJECT_ARRAY,		/* UINT64 */
	DMU_OT_PACKED_NVLIST,		/* UINT8 (XDR by nvlist_pack/unpack) */
	DMU_OT_PACKED_NVLIST_SIZE,	/* UINT64 */
	DMU_OT_BPOBJ,			/* UINT64 */
	DMU_OT_BPOBJ_HDR,		/* UINT64 */
	/* spa: */
	DMU_OT_SPACE_MAP_HEADER,	/* UINT64 */
	DMU_OT_SPACE_MAP,		/* UINT64 */
	/* zil: */
	DMU_OT_INTENT_LOG,		/* UINT64 */
	/* dmu: */
	DMU_OT_DNODE,			/* DNODE */
	DMU_OT_OBJSET,			/* OBJSET */
	/* dsl: */
	DMU_OT_DSL_DIR,			/* UINT64 */
	DMU_OT_DSL_DIR_CHILD_MAP,	/* ZAP */
	DMU_OT_DSL_DS_SNAP_MAP,		/* ZAP */
	DMU_OT_DSL_PROPS,		/* ZAP */
	DMU_OT_DSL_DATASET,		/* UINT64 */
	/* zpl: */
	DMU_OT_ZNODE,			/* ZNODE */
	DMU_OT_OLDACL,			/* Old ACL */
	DMU_OT_PLAIN_FILE_CONTENTS,	/* UINT8 */
	DMU_OT_DIRECTORY_CONTENTS,	/* ZAP */
	DMU_OT_MASTER_NODE,		/* ZAP */
	DMU_OT_UNLINKED_SET,		/* ZAP */
	/* zvol: */
	DMU_OT_ZVOL,			/* UINT8 */
	DMU_OT_ZVOL_PROP,		/* ZAP */
	/* other; for testing only! */
	DMU_OT_PLAIN_OTHER,		/* UINT8 */
	DMU_OT_UINT64_OTHER,		/* UINT64 */
	DMU_OT_ZAP_OTHER,		/* ZAP */
	/* new object types: */
	DMU_OT_ERROR_LOG,		/* ZAP */
	DMU_OT_SPA_HISTORY,		/* UINT8 */
	DMU_OT_SPA_HISTORY_OFFSETS,	/* spa_his_phys_t */
	DMU_OT_POOL_PROPS,		/* ZAP */
	DMU_OT_DSL_PERMS,		/* ZAP */
	DMU_OT_ACL,			/* ACL */
	DMU_OT_SYSACL,			/* SYSACL */
	DMU_OT_FUID,			/* FUID table (Packed NVLIST UINT8) */
	DMU_OT_FUID_SIZE,		/* FUID table size UINT64 */
	DMU_OT_NEXT_CLONES,		/* ZAP */
	DMU_OT_SCAN_QUEUE,		/* ZAP */
	DMU_OT_USERGROUP_USED,		/* ZAP */
	DMU_OT_USERGROUP_QUOTA,		/* ZAP */
	DMU_OT_USERREFS,		/* ZAP */
	DMU_OT_DDT_ZAP,			/* ZAP */
	DMU_OT_DDT_STATS,		/* ZAP */
	DMU_OT_SA,			/* System attr */
	DMU_OT_SA_MASTER_NODE,		/* ZAP */
	DMU_OT_SA_ATTR_REGISTRATION,	/* ZAP */
	DMU_OT_SA_ATTR_LAYOUTS,		/* ZAP */
	DMU_OT_SCAN_XLATE,		/* ZAP */
	DMU_OT_DEDUP,			/* fake dedup BP from ddt_bp_create() */
	DMU_OT_DEADLIST,		/* ZAP */
	DMU_OT_DEADLIST_HDR,		/* UINT64 */
	DMU_OT_DSL_CLONES,		/* ZAP */
	DMU_OT_BPOBJ_SUBOBJ,		/* UINT64 */
	DMU_OT_NUMTYPES,

//	DMU_OTN_UINT8_DATA = DMU_OT(DMU_BSWAP_UINT8, B_FALSE, B_FALSE),
//	DMU_OTN_UINT8_METADATA = DMU_OT(DMU_BSWAP_UINT8, B_TRUE, B_FALSE),
//	DMU_OTN_UINT16_DATA = DMU_OT(DMU_BSWAP_UINT16, B_FALSE, B_FALSE),
//	DMU_OTN_UINT16_METADATA = DMU_OT(DMU_BSWAP_UINT16, B_TRUE, B_FALSE),
//	DMU_OTN_UINT32_DATA = DMU_OT(DMU_BSWAP_UINT32, B_FALSE, B_FALSE),
//	DMU_OTN_UINT32_METADATA = DMU_OT(DMU_BSWAP_UINT32, B_TRUE, B_FALSE),
//	DMU_OTN_UINT64_DATA = DMU_OT(DMU_BSWAP_UINT64, B_FALSE, B_FALSE),
//	DMU_OTN_UINT64_METADATA = DMU_OT(DMU_BSWAP_UINT64, B_TRUE, B_FALSE),
//	DMU_OTN_ZAP_DATA = DMU_OT(DMU_BSWAP_ZAP, B_FALSE, B_FALSE),
//	DMU_OTN_ZAP_METADATA = DMU_OT(DMU_BSWAP_ZAP, B_TRUE, B_FALSE),
//
//	DMU_OTN_UINT8_ENC_DATA = DMU_OT(DMU_BSWAP_UINT8, B_FALSE, B_TRUE),
//	DMU_OTN_UINT8_ENC_METADATA = DMU_OT(DMU_BSWAP_UINT8, B_TRUE, B_TRUE),
//	DMU_OTN_UINT16_ENC_DATA = DMU_OT(DMU_BSWAP_UINT16, B_FALSE, B_TRUE),
//	DMU_OTN_UINT16_ENC_METADATA = DMU_OT(DMU_BSWAP_UINT16, B_TRUE, B_TRUE),
//	DMU_OTN_UINT32_ENC_DATA = DMU_OT(DMU_BSWAP_UINT32, B_FALSE, B_TRUE),
//	DMU_OTN_UINT32_ENC_METADATA = DMU_OT(DMU_BSWAP_UINT32, B_TRUE, B_TRUE),
//	DMU_OTN_UINT64_ENC_DATA = DMU_OT(DMU_BSWAP_UINT64, B_FALSE, B_TRUE),
//	DMU_OTN_UINT64_ENC_METADATA = DMU_OT(DMU_BSWAP_UINT64, B_TRUE, B_TRUE),
//	DMU_OTN_ZAP_ENC_DATA = DMU_OT(DMU_BSWAP_ZAP, B_FALSE, B_TRUE),
//	DMU_OTN_ZAP_ENC_METADATA = DMU_OT(DMU_BSWAP_ZAP, B_TRUE, B_TRUE),
} dmu_object_type_t;

typedef enum dmu_object_byteswap {
    DMU_BSWAP_UINT8,
    DMU_BSWAP_UINT16,
    DMU_BSWAP_UINT32,
    DMU_BSWAP_UINT64,
    DMU_BSWAP_ZAP,
    DMU_BSWAP_DNODE,
    DMU_BSWAP_OBJSET,
    DMU_BSWAP_ZNODE,
    DMU_BSWAP_OLDACL,
    DMU_BSWAP_ACL,
    DMU_BSWAP_NUMFUNCS
} dmu_object_byteswap_t;

typedef struct dmu_object_type_info {
    dmu_object_byteswap_t   ot_byteswap;
    boolean_t       ot_metadata;
    boolean_t       ot_dbuf_metadata_cache;
    boolean_t       ot_encrypt;
    const char      *ot_name;
} dmu_object_type_info_t;

const dmu_object_type_info_t dmu_ot[DMU_OT_NUMTYPES] = {
	{DMU_BSWAP_UINT8,  TRUE,  FALSE, FALSE, "unallocated"		},
	{DMU_BSWAP_ZAP,    TRUE,  TRUE,  FALSE, "object directory"	},
	{DMU_BSWAP_UINT64, TRUE,  TRUE,  FALSE, "object array"		},
	{DMU_BSWAP_UINT8,  TRUE,  FALSE, FALSE, "packed nvlist"		},
	{DMU_BSWAP_UINT64, TRUE,  FALSE, FALSE, "packed nvlist size"	},
	{DMU_BSWAP_UINT64, TRUE,  FALSE, FALSE, "bpobj"			},
	{DMU_BSWAP_UINT64, TRUE,  FALSE, FALSE, "bpobj header"		},
	{DMU_BSWAP_UINT64, TRUE,  FALSE, FALSE, "SPA space map header"	},
	{DMU_BSWAP_UINT64, TRUE,  FALSE, FALSE, "SPA space map"		},
	{DMU_BSWAP_UINT64, TRUE,  FALSE, TRUE,  "ZIL intent log"	},
	{DMU_BSWAP_DNODE,  TRUE,  FALSE, TRUE,  "DMU dnode"		},
	{DMU_BSWAP_OBJSET, TRUE,  TRUE,  FALSE, "DMU objset"		},
	{DMU_BSWAP_UINT64, TRUE,  TRUE,  FALSE, "DSL directory"		},
	{DMU_BSWAP_ZAP,    TRUE,  TRUE,  FALSE, "DSL directory child map"},
	{DMU_BSWAP_ZAP,    TRUE,  TRUE,  FALSE, "DSL dataset snap map"	},
	{DMU_BSWAP_ZAP,    TRUE,  TRUE,  FALSE, "DSL props"		},
	{DMU_BSWAP_UINT64, TRUE,  TRUE,  FALSE, "DSL dataset"		},
	{DMU_BSWAP_ZNODE,  TRUE,  FALSE, FALSE, "ZFS znode"		},
	{DMU_BSWAP_OLDACL, TRUE,  FALSE, TRUE,  "ZFS V0 ACL"		},
	{DMU_BSWAP_UINT8,  FALSE, FALSE, TRUE,  "ZFS plain file"	},
	{DMU_BSWAP_ZAP,    TRUE,  FALSE, TRUE,  "ZFS directory"		},
	{DMU_BSWAP_ZAP,    TRUE,  FALSE, FALSE, "ZFS master node"	},
	{DMU_BSWAP_ZAP,    TRUE,  FALSE, TRUE,  "ZFS delete queue"	},
	{DMU_BSWAP_UINT8,  FALSE, FALSE, TRUE,  "zvol object"		},
	{DMU_BSWAP_ZAP,    TRUE,  FALSE, FALSE, "zvol prop"		},
	{DMU_BSWAP_UINT8,  FALSE, FALSE, TRUE,  "other uint8[]"		},
	{DMU_BSWAP_UINT64, FALSE, FALSE, TRUE,  "other uint64[]"	},
	{DMU_BSWAP_ZAP,    TRUE,  FALSE, FALSE, "other ZAP"		},
	{DMU_BSWAP_ZAP,    TRUE,  FALSE, FALSE, "persistent error log"	},
	{DMU_BSWAP_UINT8,  TRUE,  FALSE, FALSE, "SPA history"		},
	{DMU_BSWAP_UINT64, TRUE,  FALSE, FALSE, "SPA history offsets"	},
	{DMU_BSWAP_ZAP,    TRUE,  TRUE,  FALSE, "Pool properties"	},
	{DMU_BSWAP_ZAP,    TRUE,  TRUE,  FALSE, "DSL permissions"	},
	{DMU_BSWAP_ACL,    TRUE,  FALSE, TRUE,  "ZFS ACL"		},
	{DMU_BSWAP_UINT8,  TRUE,  FALSE, TRUE,  "ZFS SYSACL"		},
	{DMU_BSWAP_UINT8,  TRUE,  FALSE, TRUE,  "FUID table"		},
	{DMU_BSWAP_UINT64, TRUE,  FALSE, FALSE, "FUID table size"	},
	{DMU_BSWAP_ZAP,    TRUE,  TRUE,  FALSE, "DSL dataset next clones"},
	{DMU_BSWAP_ZAP,    TRUE,  FALSE, FALSE, "scan work queue"	},
	{DMU_BSWAP_ZAP,    TRUE,  FALSE, TRUE,  "ZFS user/group/project used" },
	{DMU_BSWAP_ZAP,    TRUE,  FALSE, TRUE,  "ZFS user/group/project quota"},
	{DMU_BSWAP_ZAP,    TRUE,  TRUE,  FALSE, "snapshot refcount tags"},
	{DMU_BSWAP_ZAP,    TRUE,  FALSE, FALSE, "DDT ZAP algorithm"	},
	{DMU_BSWAP_ZAP,    TRUE,  FALSE, FALSE, "DDT statistics"	},
	{DMU_BSWAP_UINT8,  TRUE,  FALSE, TRUE,	"System attributes"	},
	{DMU_BSWAP_ZAP,    TRUE,  FALSE, TRUE,	"SA master node"	},
	{DMU_BSWAP_ZAP,    TRUE,  FALSE, TRUE,	"SA attr registration"	},
	{DMU_BSWAP_ZAP,    TRUE,  FALSE, TRUE,	"SA attr layouts"	},
	{DMU_BSWAP_ZAP,    TRUE,  FALSE, FALSE, "scan translations"	},
	{DMU_BSWAP_UINT8,  FALSE, FALSE, TRUE,  "deduplicated block"	},
	{DMU_BSWAP_ZAP,    TRUE,  TRUE,  FALSE, "DSL deadlist map"	},
	{DMU_BSWAP_UINT64, TRUE,  TRUE,  FALSE, "DSL deadlist map hdr"	},
	{DMU_BSWAP_ZAP,    TRUE,  TRUE,  FALSE, "DSL dir clones"	},
	{DMU_BSWAP_UINT64, TRUE,  FALSE, FALSE, "bpobj subobj"		}
};

// openzfs/include/sys/fs/zfs.h
#define SPA_MINBLOCKSHIFT    9

#define SPA_LSIZEBITS       16  /* LSIZE up to 32M (2^16 * 512) */
#define SPA_PSIZEBITS       16  /* PSIZE up to 32M (2^16 * 512) */
#define SPA_ASIZEBITS       24  /* ASIZE up to 64 times larger  */

#define SPA_COMPRESSBITS    7
#define SPA_VDEVBITS        24
#define SPA_COMPRESSMASK    ((1U << SPA_COMPRESSBITS) - 1)

// zfs/include/os/linux/spl/sys/sysmacros.h
#define P2PHASE(x, align)         ((x) & ((align) - 1))

// openzfs/include/sys/bitops.h
#define BF64_GET(x, low, len)     BF64_DECODE(x, low, len)
#define BF64_GET_SB(x, low, len, shift, bias)   \
    ((BF64_GET(x, low, len) + (bias)) << (shift))
#define BF64_DECODE(x, low, len)  P2PHASE((x) >> (low), 1ULL << (len))

#define BP_GET_BYTEORDER(bp)    BF64_GET((bp)->blk_prop, 63, 1)
#define BP_GET_COMPRESS(bp)     BF64_GET((bp)->blk_prop, 32, SPA_COMPRESSBITS)
#define BP_GET_DEDUP(bp)        BF64_GET((bp)->blk_prop, 62, 1)
#define BP_GET_LEVEL(bp)        BF64_GET((bp)->blk_prop, 56, 5)
#define BP_GET_TYPE(bp)         BF64_GET((bp)->blk_prop, 48, 8)
#define BP_IS_EMBEDDED(bp)      BF64_GET((bp)->blk_prop, 39, 1)
#define BP_USES_CRYPT(bp)       BF64_GET((bp)->blk_prop, 61, 1)

#define BP_IS_REDACTED(bp) \
    (BP_IS_EMBEDDED(bp) && BPE_GET_ETYPE(bp) == BP_EMBEDDED_TYPE_REDACTED)

#define BP_GET_CHECKSUM(bp)     \
    (BP_IS_EMBEDDED(bp) ? ZIO_CHECKSUM_OFF : \
    BF64_GET((bp)->blk_prop, 40, 8))

#define BP_GET_LOGICAL_BIRTH(bp)    (bp)->blk_birth_word[1]
#define BP_GET_PHYSICAL_BIRTH(bp)   (bp)->blk_birth_word[0]

#define BP_GET_BIRTH(bp)                    \
    (BP_IS_EMBEDDED(bp) ? 0 :               \
    BP_GET_PHYSICAL_BIRTH(bp) ? BP_GET_PHYSICAL_BIRTH(bp) : \
    BP_GET_LOGICAL_BIRTH(bp))

#define BP_GET_FILL(bp)             \
    ((BP_IS_ENCRYPTED(bp)) ? BF64_GET((bp)->blk_fill, 0, 32) : \
    ((BP_IS_EMBEDDED(bp)) ? 1 : (bp)->blk_fill))

// ASSERT(BP_IS_EMBEDDED(bp) is removed from all BPE_GET_*
#define BPE_GET_ETYPE(bp)   BF64_GET((bp)->blk_prop, 40, 8)
#define BPE_GET_LSIZE(bp)   BF64_GET_SB((bp)->blk_prop, 0, 25, 0, 1)
#define BPE_GET_PSIZE(bp)   BF64_GET_SB((bp)->blk_prop, 25, 7, 0, 1)

#define BP_GET_LSIZE(bp)    \
    (BP_IS_EMBEDDED(bp) ?   \
    (BPE_GET_ETYPE(bp) == BP_EMBEDDED_TYPE_DATA ? BPE_GET_LSIZE(bp) : 0): \
    BF64_GET_SB((bp)->blk_prop, 0, SPA_LSIZEBITS, SPA_MINBLOCKSHIFT, 1))

#define BP_GET_PSIZE(bp)    \
    (BP_IS_EMBEDDED(bp) ? 0 : \
    BF64_GET_SB((bp)->blk_prop, 16, SPA_PSIZEBITS, SPA_MINBLOCKSHIFT, 1))

#define DVA_GET_ASIZE(dva)  BF64_GET_SB((dva)->dva_word[0], 0, SPA_ASIZEBITS, SPA_MINBLOCKSHIFT, 0)
#define DVA_GET_VDEV(dva)   BF64_GET((dva)->dva_word[0], 32, SPA_VDEVBITS)
#define DVA_GET_OFFSET(dva) BF64_GET_SB((dva)->dva_word[1], 0, 63, SPA_MINBLOCKSHIFT, 0)
#define DVA_GET_GANG(dva)   BF64_GET((dva)->dva_word[1], 63, 1)
#define DVA_IS_VALID(dva)   (DVA_GET_ASIZE(dva) != 0)

#define DVA_EQUAL(dva1, dva2)   \
    ((dva1)->dva_word[1] == (dva2)->dva_word[1] && \
    (dva1)->dva_word[0] == (dva2)->dva_word[0])

typedef enum bp_embedded_type {
    BP_EMBEDDED_TYPE_DATA,
    BP_EMBEDDED_TYPE_RESERVED, /* Reserved for Delphix byteswap feature. */
    BP_EMBEDDED_TYPE_REDACTED,
    NUM_BP_EMBEDDED_TYPES
} bp_embedded_type_t;

typedef struct dva {
    uint64_t    dva_word[2];
} dva_t;

// openzfs/include/sys/spa_checksum.h
typedef struct zio_cksum {
    uint64_t    zc_word[4];
} zio_cksum_t;

#define ZIO_CHECKSUM_IS_ZERO(zc) \
    (0 == ((zc)->zc_word[0] | (zc)->zc_word[1] | \
    (zc)->zc_word[2] | (zc)->zc_word[3]))

#define SPA_DVAS_PER_BP 3       /* Number of DVAs in a bp   */

#define DVA_IS_EMPTY(dva)   ((dva)->dva_word[0] == 0ULL &&  \
                (dva)->dva_word[1] == 0ULL)

#define BP_IDENTITY(bp)     (ASSERT(!BP_IS_EMBEDDED(bp)), &(bp)->blk_dva[0])
#define BP_IS_GANG(bp)      \
    (BP_IS_EMBEDDED(bp) ? B_FALSE : DVA_GET_GANG(BP_IDENTITY(bp)))

#define BP_IS_HOLE(bp) \
    (!BP_IS_EMBEDDED(bp) && DVA_IS_EMPTY(BP_IDENTITY(bp)))

// XXX simplified definition
#define BP_IS_ENCRYPTED(bp)         \
    (BP_USES_CRYPT(bp) &&           \
    BP_GET_LEVEL(bp) <= 0) //&&        \
    DMU_OT_IS_ENCRYPTED(BP_GET_TYPE(bp)))

// XXX simplified definition
#define BP_IS_AUTHENTICATED(bp)         \
    (BP_USES_CRYPT(bp) &&           \
    BP_GET_LEVEL(bp) <= 0) //&&        \
    !DMU_OT_IS_ENCRYPTED(BP_GET_TYPE(bp)))

#define BP_GET_IV2(bp)              \
    (ASSERT(BP_IS_ENCRYPTED(bp)),       \
    BF64_GET((bp)->blk_fill, 32, 32))

#define BP_GET_NDVAS(bp)    \
    (BP_IS_EMBEDDED(bp) ? 0 : \
    !!DVA_GET_ASIZE(&(bp)->blk_dva[0]) + \
    !!DVA_GET_ASIZE(&(bp)->blk_dva[1]) + \
    (!!DVA_GET_ASIZE(&(bp)->blk_dva[2]) * !BP_IS_ENCRYPTED(bp)))

#define BP_HAS_INDIRECT_MAC_CKSUM(bp)       \
    (BP_USES_CRYPT(bp) && BP_GET_LEVEL(bp) > 0)

#define BP_IS_PROTECTED(bp)         \
    (BP_IS_ENCRYPTED(bp) || BP_IS_AUTHENTICATED(bp))

#define BP_SPRINTF_LEN  400
#define	SNPRINTF_BLKPTR(func, ws, buf, size, bp, type, checksum, compress) \
{									\
	/*static const char *const copyname[] = { "zero", "single", "double", "triple" };*/			\
	static const char *const copyname[] = { "", "", "", "" };			\
	int len = 0; \
	int copies = 0;							\
	const char *crypt_type;						\
	if (bp != NULL) {						\
		if (BP_IS_ENCRYPTED(bp)) {				\
			crypt_type = " encrypted";			\
		} else if (BP_IS_AUTHENTICATED(bp)) {			\
			crypt_type = " authenticated";			\
		} else if (BP_HAS_INDIRECT_MAC_CKSUM(bp)) {		\
			crypt_type = " indirect-MAC";			\
		} else {						\
			crypt_type = "";			\
		}							\
	}								\
	if (bp == NULL) {						\
		len += func(buf + len, size - len, "<NULL>");		\
	} else if (BP_IS_HOLE(bp)) {					\
		len += func(buf + len, size - len,			\
		    "HOLE [L%llu %s] "					\
		    "size=%llxL B=%llxL",				\
		    (u_longlong_t)BP_GET_LEVEL(bp),			\
		    type,						\
		    (u_longlong_t)BP_GET_LSIZE(bp),			\
		    (u_longlong_t)BP_GET_LOGICAL_BIRTH(bp));		\
	} else if (BP_IS_EMBEDDED(bp)) {				\
		len = func(buf + len, size - len,			\
		    "EMBEDDED [L%llu %s] et=%u %s "			\
		    "size=%llxL/%llxP B=%llxL",			\
		    (u_longlong_t)BP_GET_LEVEL(bp),			\
		    type,						\
		    (int)BPE_GET_ETYPE(bp),				\
		    compress,						\
		    (u_longlong_t)BPE_GET_LSIZE(bp),			\
		    (u_longlong_t)BPE_GET_PSIZE(bp),			\
		    (u_longlong_t)BP_GET_LOGICAL_BIRTH(bp));		\
	} else if (BP_IS_REDACTED(bp)) {				\
		len += func(buf + len, size - len,			\
		    "REDACTED [L%llu %s] size=%llxL B=%llxL",	\
		    (u_longlong_t)BP_GET_LEVEL(bp),			\
		    type,						\
		    (u_longlong_t)BP_GET_LSIZE(bp),			\
		    (u_longlong_t)BP_GET_LOGICAL_BIRTH(bp));		\
	} else {							\
		for (int d = 0; d < BP_GET_NDVAS(bp); d++) {		\
			const dva_t *dva = &bp->blk_dva[d];		\
			if (DVA_IS_VALID(dva))				\
				copies++;				\
			len += func(buf + len, size - len,		\
			    "%llx:%llx:%llx%c", 		\
			    (u_longlong_t)DVA_GET_VDEV(dva),		\
			    (u_longlong_t)DVA_GET_OFFSET(dva),		\
			    (u_longlong_t)DVA_GET_ASIZE(dva),		\
			    ws);					\
		}							\
		ASSERT3S(copies, >, 0);					\
		if (BP_IS_ENCRYPTED(bp)) {				\
			len += func(buf + len, size - len,		\
			    "salt=%llx iv=%llx:%llx%c",			\
			    (u_longlong_t)bp->blk_dva[2].dva_word[0],	\
			    (u_longlong_t)bp->blk_dva[2].dva_word[1],	\
			    (u_longlong_t)BP_GET_IV2(bp),		\
			    ws);					\
		}							\
		if (BP_IS_GANG(bp) &&					\
		    DVA_GET_ASIZE(&bp->blk_dva[2]) <=			\
		    DVA_GET_ASIZE(&bp->blk_dva[1]) / 2)			\
			copies--;					\
		len += func(buf + len, size - len,			\
		    "[L%llu %s] %s %s%s%s%s%s%s%c"			\
		    "size=%llxL/%llxP%c" /*fill=%llu%c"*/	\
		    /* "size=%llxL/%llxP B=%llx/%llx%c" fill=%llu%c"*/	\
		    /*"cksum=%016llx:%016llx:%016llx:%016llx",*/		\
		    "cksum=%llx:%llx:%llx:%llx",		\
		    (u_longlong_t)BP_GET_LEVEL(bp),			\
		    type,						\
		    checksum,						\
		    compress,						\
		    crypt_type,						\
		    BP_GET_BYTEORDER(bp) == 0 ? " BE" : "",		\
		    BP_IS_GANG(bp) ? " gang" : "",		\
		    BP_GET_DEDUP(bp) ? " dedup" : "",		\
		    copyname[copies],					\
		    ws,							\
		    (u_longlong_t)BP_GET_LSIZE(bp),			\
		    (u_longlong_t)BP_GET_PSIZE(bp),			\
		    /*(u_longlong_t)BP_GET_LOGICAL_BIRTH(bp),		\
		    (u_longlong_t)BP_GET_BIRTH(bp),*/			\
		    /*(u_longlong_t)BP_GET_FILL(bp),*/			\
		    ws,							\
		    (u_longlong_t)bp->blk_cksum.zc_word[0],		\
		    (u_longlong_t)bp->blk_cksum.zc_word[1],		\
		    (u_longlong_t)bp->blk_cksum.zc_word[2],		\
		    (u_longlong_t)bp->blk_cksum.zc_word[3]);		\
	}								\
	ASSERT(len < size);						\
}

typedef struct blkptr {
    dva_t       blk_dva[SPA_DVAS_PER_BP]; /* Data Virtual Addresses */
    uint64_t    blk_prop;   /* size, compression, type, etc     */
    uint64_t    blk_pad[2]; /* Extra space for the future       */
    uint64_t    blk_birth_word[2];
    uint64_t    blk_fill;   /* fill count               */
    zio_cksum_t blk_cksum;  /* 256-bit checksum         */

    bool is_valid() const {
        if(BP_IS_EMBEDDED(this)) {
            // it's hard to validate embedded bp, so return false for now
            return false;
        }
        
        if( !DVA_IS_VALID(&blk_dva[0]) || !DVA_IS_VALID(&blk_dva[1]) || !DVA_IS_VALID(&blk_dva[2]) ) {
            return false;
        }

        if( DVA_GET_ASIZE(&blk_dva[0]) != DVA_GET_ASIZE(&blk_dva[1]) || DVA_GET_ASIZE(&blk_dva[0]) != DVA_GET_ASIZE(&blk_dva[2]) ) {
            return false;
        }

        if( DVA_EQUAL(&blk_dva[0], &blk_dva[1]) || DVA_EQUAL(&blk_dva[0], &blk_dva[2]) || DVA_EQUAL(&blk_dva[1], &blk_dva[2]) ) {
            return false;
        }

        if( BP_GET_CHECKSUM(this) >= ZIO_CHECKSUM_FUNCTIONS || BP_GET_COMPRESS(this) >= ZIO_COMPRESS_FUNCTIONS ) {
            return false;
        }

        if( BP_GET_LSIZE(this) == 0 || BP_GET_PSIZE(this) == 0 ) {
            return false;
        }

        if( ZIO_CHECKSUM_IS_ZERO(&blk_cksum) ) {
            return false;
        }

        if( BP_GET_TYPE(this) == 0 || BP_GET_TYPE(this) >=  DMU_OT_NUMTYPES ){
            return false;
        }

        if( BP_GET_PHYSICAL_BIRTH(this) == 0 && BP_GET_LOGICAL_BIRTH(this) == 0 ){
            return false;
        }

        if( BP_GET_PHYSICAL_BIRTH(this) > 0x10000000000 || BP_GET_LOGICAL_BIRTH(this) > 0x10000000000 ){
            return false;
        }

        // XXX showing only little-endian for now, but big-endian is also valid
        if( BP_GET_BYTEORDER(this) != 1 ){
            return false;
        }

#define MAX_VDEV 0x10
        // vdevs > MAX_VDEV are also legit, but unlikely
        if( DVA_GET_VDEV(&blk_dva[0]) > MAX_VDEV || DVA_GET_VDEV(&blk_dva[1]) > MAX_VDEV || DVA_GET_VDEV(&blk_dva[2]) > MAX_VDEV ){
            return false;
        }

        return true;
    }

    std::string to_string() const {
        static const char *checksum_names[] = { "INH", "ON", "OFF", "LABEL", "GANG_HDR", "ZILOG", "FL2", "FL4", "SHA256", "ZILOG2", "NOPARITY", "SHA512", "SKEIN", "EDONR", "BLAKE3" };
        static const char *compress_names[] = { "ERIT", "ON", "OFF", "LZJB", "EMPTY", "GZ1", "GZ2", "GZ3", "GZ4", "GZ5", "GZ6", "GZ7", "GZ8", "GZ9", "ZLE", "LZ4", "ZSTD" };

        const char *checksum = "???";
        const char *compress = "???";
        const char *type = "???";
        char buf[BP_SPRINTF_LEN];

        if (!BP_IS_EMBEDDED(this)) {
            if( BP_GET_CHECKSUM(this) < ZIO_CHECKSUM_FUNCTIONS ){
                checksum = checksum_names[BP_GET_CHECKSUM(this)];
            } else {
                checksum = "INVALID";
            }
        }

        if( BP_GET_COMPRESS(this) < ZIO_COMPRESS_FUNCTIONS ){
            compress = compress_names[BP_GET_COMPRESS(this)];
        } else {
            compress = "INVALID";
        }

        if( BP_GET_TYPE(this) < DMU_OT_NUMTYPES ){
            type = dmu_ot[BP_GET_TYPE(this)].ot_name;
        }

        SNPRINTF_BLKPTR(snprintf, ' ', buf, BP_SPRINTF_LEN, this, type, checksum, compress);
        return buf;
    }
} blkptr_t;

static_assert(sizeof(blkptr_t) == 0x80, "blkptr_t size mismatch");

class ZFSBlkPtrFinder : public Finder {
    size_t m_block_size = sizeof(blkptr_t);
    int m_level = -1;
    int64_t m_max_psize = -1;

    public:
    void set_block_size(size_t size) override {
        if( size < sizeof(blkptr_t))
            throw std::invalid_argument("ZFSBlkPtrFinder: block size must be >= sizeof(blkptr_t)");
        m_block_size = size;
    }

    const char* name() const override {
        return "ZFS";
    }

    void set_level(int level) {
        m_level = level;
    }

    void set_max_psize(int64_t max_psize) {
        m_max_psize = max_psize;
    }

    size_t get_overlap() const override {
        return m_block_size - 1;
    }

    void process_chunk(const Chunk& chunk) override {
        m_verbosity = -1; // suppress found() output because we use our own
        if( m_block_size < sizeof(blkptr_t) )
            throw std::invalid_argument("ZFSBlkPtrFinder: block size must be >= sizeof(blkptr_t)");

        if (chunk.size < m_block_size) return;
        char* chunk_end_ = chunk.data + chunk.size - m_block_size;

        for( char* ptr = chunk.data; ptr <= chunk_end_ && !g_stop; ptr += m_step ){
            const blkptr_t* bp = (const blkptr_t*)ptr;
            if( bp->is_valid() ){
                if( m_level != -1 && BP_GET_LEVEL(bp) != m_level ){
                    continue;
                }
                if( m_max_psize != -1 && BP_GET_PSIZE(bp) > m_max_psize ){
                    continue;
                }
                uint64_t offset = ptr - chunk.data + chunk.pos;
                found(0, chunk, ptr);
                printf("%12" PRIx64 ": %s\n", offset, bp->to_string().c_str());
            }
        }
    }
};
