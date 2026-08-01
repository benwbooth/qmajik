/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1f48_2ea4 at 1f48:2ea4
 * Census entries: 1758:2EA4
 */


undefined2 __cdecl16far FUN_1f48_2ea4(undefined4 param_1,undefined2 param_2,undefined2 param_3)

{
  int *piVar1;
  int iVar2;
  undefined2 uVar3;
  undefined2 uVar4;
  
  uVar4 = 0x4fe3;
  iVar2 = FUN_174e_0573(0x14,0x4fe3);
  uVar3 = (undefined2)((ulong)param_1 >> 0x10);
  FUN_1f48_2f7b(3,10 < iVar2,*(undefined2 *)((int)param_1 + 0x12),0xffff,param_2,param_3);
  if (((DAT_5057_0135._2_2_ != DAT_5057_0145) || ((int)DAT_5057_0135 != DAT_5057_0143)) &&
     (iVar2 = FUN_174e_0573(0x14,uVar4), iVar2 < 5)) {
    FUN_141d_2a22((int)DAT_5057_0135,DAT_5057_0135._2_2_,(int)param_1,uVar3);
  }
  if ((DAT_5057_0135._2_2_ != DAT_5057_0145) || ((int)DAT_5057_0135 != DAT_5057_0143)) {
    iVar2 = FUN_3bd6_2237((int)DAT_5057_0135,DAT_5057_0135._2_2_);
    piVar1 = (int *)((int)DAT_5057_0135 + 0x24);
    *piVar1 = *piVar1 + iVar2;
  }
  return 1;
}

