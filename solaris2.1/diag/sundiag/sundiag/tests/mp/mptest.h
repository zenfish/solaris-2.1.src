/*
 *
 * @(#)mptest.h - Rev 1.9 - 8/26/92
 * mptest.h:  header file for mptest.c.
 *
 */

#define ONE_TEST                    1
#define TWO_TESTS                   2
#define THREE_TESTS                 3
#define FOUR_TESTS                  4
#define ALL_TESTS_ENABLED           0xf
#define CACHE_TIMEOUT               2000000

/* error code */
#define OPEN_FILE_ERR               20
#define MMAP_ERR                    21
#define SHMGET_ERR                  22
#define RDM_COMPARE_ERR             23
#define FORK_ERR	            24
#define OPEN_KMEM_ERR               26
#define OPEN_MEM_ERR                27
#define IOCTL_ERR                   28
#define CACHE_TEST_MMAP_ERR         29
#define NUMBER_TESTS_ERR            30
#define NUM_PROCESSORS_ENABLED_ERR  31
#define CANNOT_RUN_MP               32
#define NOT_MP_SYSTEM               33
#define OPEN_DEV_NULL_ERR           34
#define MIOCSPAM_ERR                35
#define GETNEXTBITMSK_ERR           36
#define ONE_LINE_CACHE_ERR          37
#define MULTI_LINE_CACHE_ERR        38
#define SUBTEST_SELECT_ERR          39
#define MPLOCK_FAIL                 40
#define SHMEM_FAIL                  41
#define UADMIN_ERR                  42
#define EXCEED_NUM                  43
#define SHMAT_ERR                   44
#define CHILD_FAIL                  45

/* shared memory and i/o tests define */
#define MAX_STRING                  50 
#define CACHE_BLOCK                 512
#define BLOCK_SIZE                  16
#define CLEAR                       0
#define FALSE                       0
#define PATTERN                     0x10
#define FLAG_SIZE                   16   
#define DONE_READING                2
#define DONE_WRITING                1
#define CACHE_LINE                  32
