# Solaris 2.1 Source CD Recovery

## What This Is

A CD-ROM containing the **Solaris 2.1 source tree** from Sun Microsystems, dated **January 20, 1993**. The disc contains OS/networking source, OpenWindows, XGL graphics, build tools, man pages, diagnostics, and packaging — 33,501 files, 463 MB extracted.

Copyright header: `(C) 1993 Sun Microsystems, Inc.`, 2550 Garcia Avenue, Mountain View, CA.

## The Disc

- **Format**: Sun UFS1 filesystem with VTOC disk label (big-endian, SPARC)
- **Geometry**: `SUN1.3G cyl 1965 alt 2 hd 17 sec 80`
- **Block size**: 8192 bytes, fragment size 1024 bytes
- **53 cylinder groups**, 271,360 inodes
- **Last mount point**: `/usr2g`
- **Last written**: 1993-01-20 15:50:57 PST

macOS sees the CD partition scheme (`CD_partition_scheme` → `CD_ROM_Mode_1`) but cannot mount the UFS1 filesystem — Apple dropped UFS support years ago.

## How It Was Read (macOS, 2026-03-10)

### Hardware

USB optical drive, disc appeared as `/dev/disk22` (whole) and `/dev/disk22s0` (data partition).

### Step 1: Identify the filesystem

```bash
# macOS sees it but can't mount it
diskutil info /dev/disk22s0
# → "File System: None", "Partition Type: CD_ROM_Mode_1", "Device Block Size: 2048"

# First sector reveals a Sun disk label
sudo dd if=/dev/disk22s0 bs=2048 count=1 2>/dev/null | xxd | head -3
# → "SUN1.3G cyl 1965 alt 2 hd 17 sec 80"

# Confirm UFS magic (0x00011954) at superblock offset
sudo dd if=/dev/disk22s0 bs=1 skip=$((8192 + 0x55C)) count=4 2>/dev/null | xxd
# → 0001 1954
```

### Step 2: Image the partition

```bash
# Image just the data partition (589 MB, ~10 min at ~1 MB/s USB CD speed)
sudo dd if=/dev/disk22s0 of=/tmp/solaris-s0.img bs=65536 status=progress
# 589414400 bytes transferred in 463s
```

### Step 3: Read with Sleuthkit

macOS has no UFS mount support. Docker/QEMU VMs lacked the UFS kernel module. The solution: **Sleuthkit** (`brew install sleuthkit`), a forensic toolkit that reads UFS in userspace.

```bash
# Filesystem info
fsstat -f ufs1 /tmp/solaris-s0.img

# List root directory
fls -f ufs1 /tmp/solaris-s0.img

# Full recursive listing
fls -r -f ufs1 /tmp/solaris-s0.img > FULL_LISTING.txt

# Extract all files
tsk_recover -f ufs1 -e /tmp/solaris-s0.img /Volumes/yyy/solaris/

# Read individual files by inode
icat -f ufs1 /tmp/solaris-s0.img 3    # Copyright file (inode 3)
```

### What Didn't Work

- **macOS `mount`**: No UFS support since ~Snow Leopard, never supported Sun UFS variant
- **macOS `hdiutil`**: Hung trying to parse the Sun VTOC
- **7-zip**: Supports ext2/3/4, HFS, NTFS, FAT, ISO — but not UFS
- **Docker (Colima)**: Loop devices unavailable inside containers on macOS
- **Colima VM SSH**: Minimal Alpine kernel, no UFS module, `modprobe ufs` denied
- **Custom Python UFS parser**: Successfully parsed the superblock but the non-standard field offsets in this Sun UFS variant made inode reading unreliable
- **`fuse-t`**: Installed, but no UFS FUSE driver exists for macOS

### Disc Images

The raw partition image (`solaris-s0.img`) can be re-read with Sleuthkit or mounted on any Linux system:

```bash
# Linux mount (if you have one)
sudo mount -t ufs -o ro,ufstype=sun /path/to/solaris-s0.img /mnt/solaris
```

## Contents

```
solaris/
├── Copyright                    # Sun standard copyright notice
├── README                       # Original disc README
├── NISPLUS.TAR                  # NIS+ distribution (recovered deleted file)
├── NISPLUS.4.1.README           # NIS+ readme (recovered deleted file)
├── hsun4.o, hsun4c.o            # SPARC boot objects (recovered deleted files)
├── hsfs.mnt                     # HSFS mount helper (recovered deleted file)
├── inst.rr                      # Install script (recovered deleted file)
├── FULL_LISTING.txt             # Complete recursive file listing (58,611 entries)
├── README.md                    # This file
└── solaris2.1/
    ├── build_env/               # Build environment (SUNWgt, patches, tools)
    ├── diag/                    # Diagnostics
    ├── graphics/                # XGL graphics library source
    ├── imps/                    # Implementation details
    ├── install/                 # Installation system
    ├── make.out/                # Build output/logs
    ├── manpage/                 # Man pages
    ├── os-net/                  # OS and networking source code
    ├── ow/                      # OpenWindows source (libs, fonts, tools, examples)
    ├── set/                     # Package sets
    └── snag/                    # Bug/issue tracking
```

**Stats**: 33,501 files, 2,629 directories, 463 MB extracted.

## Notes

- One file (`os-net/.../Help`) failed extraction due to APFS case-insensitive collision (a `help` and `Help` existed in the same directory).
- Several deleted files were recovered by Sleuthkit (marked `realloc` in the listing) — `NISPLUS.TAR`, boot objects, etc. These predate the final disc burn.
- The disc had two slow/scratchy regions (~48 MB and ~197 MB marks) that caused read speed to drop from ~1 MB/s to ~25 kB/s briefly, but all data was recovered.
