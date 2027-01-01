#pragma once
struct sockaddr { unsigned short sa_family; char sa_data[14]; };      /* ours: the kernel's headers want it from a libc */
struct timespec { long tv_sec, tv_nsec; };
