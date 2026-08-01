/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3f51_1cfa at 3f51:1cfa
 * Census entries: 3761:1CFA
 */


undefined2 __cdecl16far FUN_3f51_1cfa(undefined4 param_1,int param_2,int param_3)

{
  undefined4 *puVar1;
  undefined4 uVar2;
  char *pcVar3;
  int iVar4;
  int iVar5;
  undefined2 uVar6;
  undefined4 *local_a;
  int iStack_8;
  
  uVar6 = 0x4fe3;
  pcVar3 = (char *)s_long_knife_50ae_43f6 + 6;
  puVar1 = (undefined4 *)
           *(undefined4 *)
            ((int)DAT_50ac_000a + *(int *)((int)DAT_5057_0108 + param_2 * 400 + param_3 * 8) * 4);
  while( true ) {
    local_a = (undefined4 *)puVar1;
    iStack_8 = (int)((ulong)puVar1 >> 0x10);
    if (local_a == (undefined4 *)0x0 && iStack_8 == 0) {
      uVar6 = (undefined2)((ulong)param_1 >> 0x10);
      iStack_8 = DAT_5057_0135._2_2_;
      if ((DAT_5057_0135._2_2_ == DAT_5057_0145) && ((int)DAT_5057_0135 == DAT_5057_0143)) {
        local_a = (undefined4 *)
                  FUN_1d01_17b6(8,0,1,*(undefined2 *)((int)param_1 + 0x12),0xffff,0x18);
      }
      else {
        local_a = (undefined4 *)
                  FUN_1d01_17b6(8,0,1,*(undefined2 *)((int)param_1 + 0x12),0xffff,0x15);
      }
      FUN_1af5_032c(param_2,param_3,local_a,iStack_8);
      uVar2 = *(undefined4 *)
               ((int)DAT_50ac_000e +
               *(int *)((int)DAT_5057_0108 + param_2 * 400 + param_3 * 8 + 2) * 4);
      iVar5 = (int)((ulong)uVar2 >> 0x10);
      iVar4 = (int)uVar2;
      if (((iVar4 != 0 || iVar5 != 0) && (DAT_5057_0145 == iVar5)) && (DAT_5057_0143 == iVar4)) {
        FUN_141d_3151(*(undefined2 *)((int)local_a + 0x14),*(undefined2 *)((int)local_a + 0x16),
                      0x45e,iVar4,iVar5);
      }
      if (iVar4 != 0 || iVar5 != 0) {
        FUN_141d_3151(*(undefined2 *)((int)local_a + 0x14),*(undefined2 *)((int)local_a + 0x16),
                      0x3f1,iVar4,iVar5);
      }
      return 1;
    }
    iVar4 = FUN_141d_2648(*(undefined2 *)(local_a + 5),*(undefined2 *)((int)local_a + 0x16),0x93,
                          uVar6);
    if (pcVar3 != (char *)0x0 || iVar4 != 0) break;
    puVar1 = (undefined4 *)*puVar1;
    pcVar3 = (char *)0x0;
  }
  return 0;
}

