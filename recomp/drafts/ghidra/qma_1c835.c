/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_2bbc_0c75 at 2bbc:0c75
 * Census entries: 23CC:0C75
 */


void FUN_2bbc_0c75(undefined2 param_1,undefined4 param_2)

{
  undefined4 uVar1;
  int iVar2;
  char *pcVar3;
  int iVar4;
  int iVar5;
  undefined2 uVar6;
  int iVar7;
  
  uVar6 = (undefined2)((ulong)param_2 >> 0x10);
  iVar4 = (int)param_2;
  pcVar3 = (char *)s_long_knife_50ae_43f6 + 6;
  uVar1 = *(undefined4 *)
           ((int)DAT_50ac_000e +
           *(int *)((int)DAT_5057_0108 + (uint)*(byte *)(iVar4 + 0xd) * 400 +
                    (uint)*(byte *)(iVar4 + 0xe) * 8 + 2) * 4);
  iVar7 = (int)((ulong)uVar1 >> 0x10);
  iVar5 = (int)uVar1;
  iVar2 = FUN_141d_2648(*(undefined2 *)(iVar5 + 8),*(undefined2 *)(iVar5 + 10),0x59,0x4fe3);
  uVar1 = *(undefined4 *)((uint)*(byte *)(iVar4 + 0x13) * 4 + 0x4187);
  uVar1 = *(undefined4 *)((int)uVar1 + (uint)*(byte *)(iVar4 + 0x12) * 0xb + 5);
  *(int *)(iVar2 + 0x12) =
       *(int *)(iVar2 + 0x12) + *(int *)((int)uVar1 + (uint)*(byte *)(iVar4 + 0xf) * 0x21 + 4);
  if ((DAT_5057_0145 == iVar7) && (DAT_5057_0143 == iVar5)) {
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(0xb3,(char *)s_yellow_fungus_50ae_4fa2 + 7);
  }
                    /* WARNING: Subroutine does not return */
  FUN_174e_030b(199,(char *)s_yellow_fungus_50ae_4fa2 + 7);
}

