/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1f48_2daf at 1f48:2daf
 * Census entries: 1758:2DAF
 */


undefined2 __cdecl16far
FUN_1f48_2daf(undefined2 param_1,undefined2 param_2,undefined2 param_3,undefined2 param_4)

{
  int *piVar1;
  int iVar2;
  undefined2 uVar3;
  undefined2 uVar4;
  
  uVar4 = 0x4fe3;
  iVar2 = FUN_174e_0573(0x14,0x4fe3);
  if (iVar2 < 4) {
    uVar4 = 0;
  }
  else {
    uVar3 = (undefined2)((ulong)DAT_5057_0135 >> 0x10);
    iVar2 = (int)DAT_5057_0135;
    FUN_1f48_2f7b(*(undefined1 *)(iVar2 + 0x27),*(undefined1 *)(iVar2 + 0x26),
                  *(undefined1 *)(iVar2 + 0x28),1,*(undefined1 *)(iVar2 + 0x2b),
                  *(undefined1 *)(iVar2 + 0x2c));
    if ((DAT_5057_0135._2_2_ != DAT_5057_0145) || ((int)DAT_5057_0135 != DAT_5057_0143)) {
      iVar2 = FUN_174e_0573(0x14,uVar4);
      if (iVar2 < 0xe) {
        FUN_141d_2a22((int)DAT_5057_0135,DAT_5057_0135._2_2_,param_3,param_4);
      }
    }
    iVar2 = FUN_3bd6_2237((int)DAT_5057_0135,DAT_5057_0135._2_2_);
    piVar1 = (int *)((int)DAT_5057_0135 + 0x24);
    *piVar1 = *piVar1 + iVar2;
    uVar4 = 1;
  }
  return uVar4;
}

