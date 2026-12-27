// Physical memory allocator, for user processes,
// kernel stacks, page-table pages,
// and pipe buffers. Allocates whole 4096-byte pages.

// clang-format off
#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "riscv.h"
#include "defs.h"
// clang-format on

#define TOTAL_SUPERPAGE_SIZE (8 * SUPERPGSIZE)

void freerange(void *pa_start, void *pa_end);

extern char end[]; // first address after kernel.
                   // defined by kernel.ld.

struct run {
  struct run *next;
};

struct {
  struct spinlock lock;
  struct run *freelist;
  struct run *superpage_freelist;
} kmem;

void kinit() {
  initlock(&kmem.lock, "kmem");
  freerange(end, (void *)PHYSTOP);
}

void freerange(void *pa_start, void *pa_end) {
  char *superpage_rounded_pa = (char *)SUPERPGROUNDUP((uint64)pa_start);
  char *p;

  // // check that we can allocate at least one super page
  if (superpage_rounded_pa + TOTAL_SUPERPAGE_SIZE <= (char *)pa_end) {
    p = superpage_rounded_pa;
    // start by freeing the superpages first
    for (;
         p + SUPERPGSIZE <= (char *)superpage_rounded_pa + TOTAL_SUPERPAGE_SIZE;
         p += SUPERPGSIZE) {
      superkfree(p);
    }
  } else {
    p = (char *)PGROUNDUP((uint64)pa_start);
  }

  for (; p + PGSIZE <= (char *)pa_end; p += PGSIZE)
    kfree(p);
}

// Free the page of physical memory pointed at by pa,
// which normally should have been returned by a
// call to kalloc().  (The exception is when
// initializing the allocator; see kinit above.)
void kfree(void *pa) {
  struct run *r;

  if (((uint64)pa % PGSIZE) != 0 || (char *)pa < end || (uint64)pa >= PHYSTOP)
    panic("kfree");

  // Fill with junk to catch dangling refs.
  memset(pa, 1, PGSIZE);

  r = (struct run *)pa;

  acquire(&kmem.lock);
  r->next = kmem.freelist;
  kmem.freelist = r;
  release(&kmem.lock);
}

// Allocate one 4096-byte page of physical memory.
// Returns a pointer that the kernel can use.
// Returns 0 if the memory cannot be allocated.
void *kalloc(void) {
  struct run *r;

  acquire(&kmem.lock);
  r = kmem.freelist;
  if (r)
    kmem.freelist = r->next;
  release(&kmem.lock);

  if (r)
    memset((char *)r, 5, PGSIZE); // fill with junk
  return (void *)r;
}

void *superkalloc(void) {
  struct run *superpage_r;

  acquire(&kmem.lock);
  superpage_r = kmem.superpage_freelist;
  if (superpage_r) {
    kmem.superpage_freelist = superpage_r->next;
  }
  release(&kmem.lock);

  if (superpage_r) {
    memset((char *)superpage_r, 6, SUPERPGSIZE);
  }

  return (void *)superpage_r;
}

void superkfree(void *p) {
  struct run *superpage_r;

  if (((uint64)p % SUPERPGSIZE) != 0 || (char *)p < end ||
      (uint64)p >= PHYSTOP) {
    printf("%p %d %d %d\n", p, ((uint64)p % SUPERPGSIZE) != 0, (char *)p < end,
           (uint64)p >= PHYSTOP);
    panic("superkfree");
  }

  memset(p, 2, SUPERPGSIZE);

  superpage_r = (struct run *)p;
  acquire(&kmem.lock);
  superpage_r->next = kmem.superpage_freelist;
  kmem.superpage_freelist = superpage_r;
  release(&kmem.lock);
}