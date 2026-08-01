/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_174e_3903 at 174e:3903
 * Census entries: 0F5E:3903
 */


undefined2 __cdecl16far FUN_174e_3903(void)

{
  int iVar1;
  undefined2 uVar2;
  undefined2 uVar3;
  
  uVar2 = 0x174e;
  uVar3 = 0x4fe3;
  iVar1 = FUN_174e_0573(0x14,0x4fe3);
  if (iVar1 < 3) {
    DAT_50ae_40e2 = 0xfa;
    DAT_5057_000a = 0xfa;
    FUN_174e_20cb();
    FUN_174e_21d7();
    FUN_174e_3778();
  }
  else {
    iVar1 = FUN_174e_0573(0x14,uVar3);
    if (2 < iVar1) {
      FUN_174e_39c5();
      FUN_174e_20cb();
      FUN_174e_2997();
      FUN_1d01_13ae(DAT_5057_0120);
      FUN_1f48_089e(0x1d01,DAT_5057_0120,0);
      goto LAB_174e_39b1;
    }
    FUN_174e_39c5();
    FUN_174e_20cb();
    FUN_174e_388c();
    uVar2 = 0x1d01;
    FUN_1d01_13ae(DAT_5057_0120);
  }
  FUN_1f48_089e(uVar2,DAT_5057_0120,1);
LAB_174e_39b1:
  FUN_174e_31f9(DAT_5057_0120);
  return 0;
}

