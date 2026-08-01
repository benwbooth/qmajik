/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: qma_21b3b at 31b3:000b
 * Census entries: 29C3:000B
 */


bool qma_21b3b(undefined2 param_1,undefined4 param_2)

{
  undefined4 *puVar1;
  int iVar2;
  int in_DX;
  int iVar3;
  int iVar4;
  undefined2 uVar5;
  undefined4 uStack_6;
  
  iVar4 = 0;
  uVar5 = (undefined2)((ulong)param_2 >> 0x10);
  iVar3 = (int)param_2;
  uStack_6 = (undefined4 *)*(undefined4 *)(iVar3 + 8);
  while( true ) {
    if ((undefined4 *)uStack_6 == (undefined4 *)0x0 && uStack_6._2_2_ == 0) break;
    puVar1 = (undefined4 *)FUN_141d_2693((undefined4 *)uStack_6,uStack_6._2_2_,0x412);
    uStack_6 = (undefined4 *)CONCAT22(in_DX,puVar1);
    if (puVar1 != (undefined4 *)0x0 || in_DX != 0) {
      iVar4 = iVar4 + *(int *)((int)puVar1 + 0x12);
      uStack_6 = (undefined4 *)*uStack_6;
    }
  }
  uStack_6 = (undefined4 *)*(undefined4 *)(iVar3 + 8);
  while( true ) {
    if ((undefined4 *)uStack_6 == (undefined4 *)0x0 && uStack_6._2_2_ == 0) break;
    puVar1 = (undefined4 *)FUN_141d_2693((undefined4 *)uStack_6,uStack_6._2_2_,0x40e);
    uStack_6 = (undefined4 *)CONCAT22(in_DX,puVar1);
    if (puVar1 != (undefined4 *)0x0 || in_DX != 0) {
      iVar4 = iVar4 + *(int *)((int)puVar1 + 0x12);
      uStack_6 = (undefined4 *)*uStack_6;
    }
  }
  iVar2 = FUN_174e_0573(100);
  iVar3 = FUN_3bd6_2296(iVar3,uVar5,0x41b,*(undefined1 *)((int)*(undefined4 *)(iVar3 + 0x14) + 9));
  return iVar2 < iVar3 + iVar4;
}

