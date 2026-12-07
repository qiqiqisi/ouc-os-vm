#include "kernel/types.h"
#include "user/user.h"

int global_var = 123;
int main(void){
  int local_var = 456;
  // 获取栈变量的虚拟地址
  uint64 stack_va = (uint64)&local_var;

  // 按照 Sv39 格式拆分虚拟地址
  uint64 vpn2 = (stack_va >> 30) & 0x1FF;
  uint64 vpn1 = (stack_va >> 21) & 0x1FF;
  uint64 vpn0 = (stack_va >> 12) & 0x1FF;
  uint64 offset = stack_va & 0xFFF;

  printf("\n===OUC===c1: address analysis ===\n");

  printf("stack address : 0x%lx\n", stack_va);
  printf("VPN[2] : %d\n", (int)vpn2);
  printf("VPN[1] : %d\n", (int)vpn1);
  printf("VPN[0] : %d\n", (int)vpn0);
  printf("offset : 0x%lx\n", offset);

  printf("\n===OUC===c1: address analysis Done ===\n");

  // calling vmprint() to print the current process's page table
  printf("\n===OUC===c1: vmprint() ===\n");
  if(vmprint() < 0){
    printf("vmprint failed\n");
    exit(1);
  }
  printf("\n===OUC===c1: vmprint() Done ===\n");

  exit(0);
}
