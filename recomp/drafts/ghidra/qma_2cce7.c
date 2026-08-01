/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3bd6_0f87 at 3bd6:0f87
 * Census entries: 33E6:0F87
 */


undefined2 __cdecl16far FUN_3bd6_0f87(undefined4 param_1,undefined4 param_2)

{
  uint uVar1;
  int iVar2;
  uint in_DX;
  uint uVar3;
  int iVar4;
  int iVar5;
  undefined2 uVar6;
  undefined2 uVar7;
  
  uVar6 = (undefined2)((ulong)param_1 >> 0x10);
  iVar4 = (int)param_1;
  if (*(int *)(iVar4 + 0x10) != 0x80) {
    uVar7 = (undefined2)((ulong)param_2 >> 0x10);
    iVar5 = (int)param_2;
    if (*(int *)(iVar5 + 0xc) != 0x80) {
      uVar1 = FUN_141d_2648(*(undefined2 *)(iVar4 + 0x14),*(undefined2 *)(iVar4 + 0x16),4,0x4fe3);
      uVar3 = in_DX | uVar1;
      if ((((uVar3 != 0) && (0x1d < *(int *)(uVar1 + 0x12))) && (*(int *)(uVar1 + 0x12) < 0x25)) &&
         (iVar2 = FUN_3bd6_0149(iVar4,uVar6,iVar5,uVar7), iVar2 != 1)) {
        FUN_1d01_117a(iVar4,uVar6,0x8012,0,*(undefined2 *)(iVar5 + 0x12),0,0);
        iVar5 = FUN_1d01_117a(iVar4,uVar6,0x8012,0,*(undefined2 *)(iVar5 + 0x12),0x3f1,0x68);
        *(undefined2 *)(iVar5 + 0xc) = 1;
        FUN_141d_26de(10,0,0,iVar4,uVar6,iVar5,uVar3,1,0x6e,0);
      }
      return 0;
    }
  }
  return 1;
}

