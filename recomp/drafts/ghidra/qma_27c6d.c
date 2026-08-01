/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_354c_27ad at 354c:27ad
 * Census entries: 2D5C:27AD
 */


undefined2 __cdecl16far FUN_354c_27ad(undefined4 param_1)

{
  undefined4 uVar1;
  int iVar2;
  uint uVar3;
  int iVar4;
  uint uVar5;
  int iVar6;
  int iVar7;
  
  if ((DAT_5057_0145 != param_1._2_2_) || (DAT_5057_0143 != (int)param_1)) {
    return 0;
  }
  if ((*(byte *)((int)param_1 + 0x30) & 4) != 0) {
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(DAT_5a14_0014,DAT_5a14_0016);
  }
  iVar6 = (int)*(undefined4 *)*(undefined4 *)((int)param_1 + 0x1c);
  iVar4 = (int)((ulong)*(undefined4 *)*(undefined4 *)((int)param_1 + 0x1c) >> 0x10);
  uVar1 = *(undefined4 *)((int)*(undefined4 *)((int)param_1 + 0x1c) + 4);
  iVar7 = (int)uVar1;
  iVar2 = (int)((ulong)uVar1 >> 0x10);
  if ((iVar6 != 0 || iVar4 != 0) && (iVar7 != 0 || iVar2 != 0)) {
    uVar5 = DAT_5057_0145;
    uVar3 = FUN_141d_2693(*(undefined2 *)(iVar6 + 0x14),*(undefined2 *)(iVar6 + 0x16),0x41c,0x4fe3);
    uVar5 = uVar5 | uVar3;
    if ((uVar5 != 0) &&
       (iVar4 = FUN_141d_2693(*(undefined2 *)(iVar7 + 0x14),*(undefined2 *)(iVar7 + 0x16),0x41c),
       uVar5 != 0 || iVar4 != 0)) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x61c,0x5f81);
    }
  }
                    /* WARNING: Subroutine does not return */
  FUN_174e_030b(0x601,0x5f81);
}

