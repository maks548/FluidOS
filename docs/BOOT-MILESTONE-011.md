# Milestone 011: Kernel heap

The kernel requests Limine's higher half direct map offset and uses it to access
physical pages from the page allocator. The heap splits each 4 KiB page into
aligned blocks, coalesces adjacent free blocks and returns empty pages to the
physical allocator.

The current allocator accepts individual allocations up to 4032 bytes. It has
no locking and is intended for the current single CPU kernel. It does not create
new virtual mappings or support allocations spanning pages.

At boot the kernel allocates and releases two blocks and reports
`Kernel heap check passed` on COM1. The shell command `heap` shows the
number of pages retained and bytes allocated. The boot check releases its pages,
so both counts may be zero.

The HHDM request follows the [Limine protocol header](https://github.com/limine-bootloader/limine-protocol/blob/trunk/include/limine.h).
