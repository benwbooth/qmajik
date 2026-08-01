/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_2721_00d9 at 2721:00d9
 * Census entries: 1F31:00D9
 */


int __cdecl16far FUN_2721_00d9(undefined4 *param_1)

{
  int iVar1;
  uint uVar2;
  uint in_DX;
  int iVar3;
  undefined2 uVar4;
  int iVar5;
  int iVar6;
  
  uVar4 = 0x4fe3;
  iVar6 = 0;
  iVar5 = 0;
  if ((undefined4 *)param_1 != (undefined4 *)0x0 || param_1._2_2_ != 0) {
    do {
      param_1 = (undefined4 *)*param_1;
      iVar3 = (int)param_1;
      iVar1 = (int)((ulong)param_1 >> 0x10);
      if (iVar3 == 0 && iVar1 == 0) {
        return iVar5;
      }
      uVar2 = FUN_141d_2693(*(undefined2 *)(iVar3 + 0x14),*(undefined2 *)(iVar3 + 0x16),0x464,uVar4,
                            iVar5,iVar6);
      in_DX = in_DX | uVar2;
      if (in_DX != 0) {
        FUN_227b_00cb(iVar3,iVar1,0,0);
        iVar5 = iVar3;
        iVar6 = iVar1;
      }
    } while ((*(uint *)(iVar3 + 0x10) & 1) != 0);
  }
  return iVar5;
}

