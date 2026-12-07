#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "proc.h"
#include "vm.h"

uint64
sys_exit(void)
{
  int n;
  argint(0, &n);
  kexit(n);
  return 0;  // not reached
}

uint64
sys_getpid(void)
{
  return myproc()->pid;
}

uint64
sys_fork(void)
{
  return kfork();
}

uint64
sys_wait(void)
{
  uint64 p;
  argaddr(0, &p);
  return kwait(p);
}


uint64
sys_sbrk(void)
{
  uint64 addr;
  int n;
  int type;
  struct proc *p = myproc();

  // 获取申请的内存大小和分配模式
  argint(0, &n);
  argint(1, &type);

  addr = p->sz;

  // 避免用户内存覆盖 USYSCALL 等保留页面
  if(n > 0 && (p->sz > USYSCALL ||
      (uint64)n > USYSCALL - p->sz))
    return -1;

  if(type == SBRK_EAGER){
    // 传统方式：立即分配物理页面
    if(growproc(n) < 0)
      return -1;

  } else if(type == SBRK_LAZY){
    // 延迟分配：只扩大虚拟地址空间
    if(n > 0){
      p->sz += n;
    } else if(n < 0){
      // 缩小地址空间时，释放已有物理页面
      if(growproc(n) < 0)
        return -1;
    }

  } else {
    return -1;
  }

  return addr;
}


uint64
sys_pause(void)
{
  int n;
  uint ticks0;

  argint(0, &n);
  if(n < 0)
    n = 0;
  acquire(&tickslock);
  ticks0 = ticks;
  while(ticks - ticks0 < n){
    if(killed(myproc())){
      release(&tickslock);
      return -1;
    }
    sleep(&ticks, &tickslock);
  }
  release(&tickslock);
  return 0;
}

uint64
sys_kill(void)
{
  int pid;

  argint(0, &pid);
  return kkill(pid);
}

// return how many clock tick interrupts have occurred
// since start.
uint64
sys_uptime(void)
{
  uint xticks;

  acquire(&tickslock);
  xticks = ticks;
  release(&tickslock);
  return xticks;
}

// Print the current process's page table.
uint64
sys_vmprint(void)
{
  struct proc *p = myproc();

  printf("current process: pid=%d name=%s\n",
         p->pid, p->name);

  vmprint(p->pagetable);

  return 0;
}

// TODO: print pte\pa pages\offset\PA for the given virtual address.
// Print PTE, physical page, offset and PA.
uint64
sys_vmlookup(void)
{
  struct proc *p = myproc();
  uint64 va;
  pte_t *pte;
  uint64 pa_page;
  uint64 offset;
  uint64 pa;

  // Get the virtual address from user space.
  argaddr(0, &va);

  printf("=== OUC uvmlookup ===\n");
  printf("query VA : 0x%lx\n", va);

  // Check whether the virtual address is valid.
  if(va >= MAXVA){
    printf("VA 0x%lx: not mapped\n", va);
    return 0;
  }

  // Find the corresponding page table entry.
  pte = walk(p->pagetable, va, 0);

  // Check whether the page is mapped and accessible by user.
  if(pte == 0 || (*pte & PTE_V) == 0 || (*pte & PTE_U) == 0){
    printf("VA 0x%lx: not mapped\n", va);
    return 0;
  }

  // Extract the physical page address.
  pa_page = PTE2PA(*pte);

  // Calculate the offset within the page.
  offset = va & (PGSIZE - 1);

  // Calculate the final physical address.
  pa = pa_page + offset;

  printf("VA : 0x%lx\n", va);
  printf("PTE : 0x%lx\n", *pte);
  printf("PA page : 0x%lx\n", pa_page);
  printf("offset : 0x%lx\n", offset);
  printf("PA : 0x%lx\n", pa);

  return 0;
}
