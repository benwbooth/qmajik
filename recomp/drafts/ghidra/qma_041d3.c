/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_141d_0003 at 141d:0003
 * Census entries: 0C2D:0003
 */


void FUN_141d_0003(void)

{
  int iVar1;
  int iVar2;
  undefined2 *puVar3;
  undefined2 uVar4;
  undefined2 uVar5;
  
  uVar5 = 0x4fe3;
  iVar2 = 0;
  iVar1 = FUN_4c39_022d(40000,0,0x4fe3);
  DAT_5057_0108 = CONCAT22(iVar2,iVar1);
  if (iVar1 == 0 && iVar2 == 0) {
    FUN_141d_0546();
  }
  for (iVar1 = 0; iVar1 < 100; iVar1 = iVar1 + 1) {
    for (iVar2 = 0; iVar2 < 0x32; iVar2 = iVar2 + 1) {
      uVar4 = (undefined2)((ulong)DAT_5057_0108 >> 0x10);
      *(undefined2 *)((int)DAT_5057_0108 + iVar1 * 400 + iVar2 * 8 + 2) = 0;
      *(undefined2 *)((int)DAT_5057_0108 + iVar1 * 400 + iVar2 * 8) = 0;
      *(undefined2 *)((int)DAT_5057_0108 + iVar1 * 400 + iVar2 * 8 + 4) = 0;
      *(undefined2 *)((int)DAT_5057_0108 + iVar1 * 400 + iVar2 * 8 + 6) = 0;
    }
  }
  iVar2 = 0;
  iVar1 = FUN_4c39_022d(10000,0,uVar5);
  DAT_5057_013b = CONCAT22(iVar2,iVar1);
  if (iVar1 == 0 && iVar2 == 0) {
    FUN_141d_0546();
  }
  for (iVar1 = 0; iVar1 < 100; iVar1 = iVar1 + 1) {
    for (iVar2 = 0; iVar2 < 0x32; iVar2 = iVar2 + 1) {
      uVar4 = (undefined2)((ulong)DAT_5057_013b >> 0x10);
      *(undefined1 *)((int)DAT_5057_013b + iVar1 * 100 + iVar2 * 2) = 0x20;
      *(undefined1 *)((int)DAT_5057_013b + iVar1 * 100 + iVar2 * 2 + 1) = 0;
    }
  }
  iVar2 = 0;
  iVar1 = FUN_4c39_022d(0x4b0,0,uVar5);
  DAT_50ac_000a = CONCAT22(iVar2,iVar1);
  if (iVar1 == 0 && iVar2 == 0) {
    FUN_141d_0546();
  }
  for (iVar1 = 0; iVar1 < 300; iVar1 = iVar1 + 1) {
    uVar5 = (undefined2)((ulong)DAT_50ac_000a >> 0x10);
    puVar3 = (undefined2 *)((int)DAT_50ac_000a + iVar1 * 4);
    puVar3[1] = 0;
    *puVar3 = 0;
  }
  iVar2 = 0;
  iVar1 = FUN_4c39_022d(0x104,0);
  DAT_50ac_000e = CONCAT22(iVar2,iVar1);
  if (iVar1 == 0 && iVar2 == 0) {
    FUN_141d_0546();
  }
  for (iVar1 = 0; iVar1 < 0x41; iVar1 = iVar1 + 1) {
    uVar5 = (undefined2)((ulong)DAT_50ac_000e >> 0x10);
    puVar3 = (undefined2 *)((int)DAT_50ac_000e + iVar1 * 4);
    puVar3[1] = 0;
    *puVar3 = 0;
  }
  iVar2 = 0;
  iVar1 = FUN_4c39_022d(4000,0);
  DAT_50ac_0012 = CONCAT22(iVar2,iVar1);
  if (iVar1 == 0 && iVar2 == 0) {
    FUN_141d_0546();
  }
  for (iVar1 = 0; iVar1 < 1000; iVar1 = iVar1 + 1) {
    uVar5 = (undefined2)((ulong)DAT_50ac_0012 >> 0x10);
    puVar3 = (undefined2 *)((int)DAT_50ac_0012 + iVar1 * 4);
    puVar3[1] = 0;
    *puVar3 = 0;
  }
  for (iVar1 = 9; iVar1 < 0x28; iVar1 = iVar1 + 1) {
    uVar4 = 0;
    uVar5 = FUN_4c39_022d(0x28,0);
    *(undefined2 *)(iVar1 * 4 + 0x423c) = uVar4;
    *(undefined2 *)(iVar1 * 4 + 0x423a) = uVar5;
    FUN_1d01_05c1(*(undefined2 *)(iVar1 * 4 + 0x423a),*(undefined2 *)(iVar1 * 4 + 0x423c),0x28);
  }
  FUN_4ec8_0002(1);
  DAT_5057_0127 = 0;
  DAT_613b_01d8 = 0;
  DAT_613b_01da = 0;
  DAT_613b_01dc = 0;
  DAT_5057_00fe = 0;
  DAT_613b_001e = 0;
  DAT_613b_01b2 = 0;
  DAT_613b_01b6 = 0;
  DAT_613b_0020 = 0;
  DAT_613b_01b4 = 0;
  DAT_613b_01b8 = 0;
  DAT_613b_01c0 = 0;
  DAT_613b_01be = 0;
  DAT_613b_01c4 = 0;
  DAT_613b_01c2 = 0;
  DAT_613b_01d0._2_2_ = 0;
  DAT_613b_01d0._0_2_ = 0;
  DAT_613b_01ca = 0;
  DAT_613b_01c8 = 0;
  DAT_613b_01ce = 0;
  DAT_613b_01cc = 0;
  DAT_613b_01d6 = 0;
  DAT_613b_01d4 = 0;
  DAT_613b_01c6 = 0;
  DAT_5057_0125 = 0;
  DAT_5057_0123 = 0;
  DAT_5057_0131._2_2_ = 0;
  DAT_5057_0131._0_2_ = 0;
  DAT_5057_013f._2_2_ = 0;
  DAT_5057_013f._0_2_ = 0;
  DAT_5057_0145 = 0;
  DAT_5057_0143 = 0;
  DAT_5057_000c = 0x10;
  DAT_5057_000e = 0x18;
  DAT_5057_011c = 4;
  FUN_4625_000b();
  FUN_1000_109d();
  uVar5 = FUN_4f54_004b(0,0);
  FUN_4eff_0006(uVar5);
  FUN_141d_148b();
  FUN_4625_10af();
  uVar5 = 0x4625;
  FUN_4625_10f3();
  DAT_5057_011e = 0;
  DAT_5057_0139 = 0;
  DAT_5057_0120 = 0x4b;
  DAT_5057_006c = 0;
  if (DAT_6194_0971 == 1) {
    iVar1 = FUN_1000_0fae();
    if (iVar1 != 1) {
      uVar5 = 0x1000;
      iVar1 = FUN_1000_0fae();
      if (iVar1 != 2) goto LAB_141d_041b;
    }
    uVar5 = 0x1000;
    FUN_1000_1532(9);
  }
LAB_141d_041b:
  FUN_4874_1698(uVar5);
  FUN_1000_1532(0);
  FUN_141d_0487(0x1000,DAT_5057_0120,0);
  FUN_141d_26de(0,0,0,0,0,0,0,5000,0xb1,0);
  DAT_5057_006c = 1;
  do {
    FUN_141d_2e9e(DAT_5057_011e);
    FUN_141d_0577(DAT_5057_011e);
    DAT_5057_011e = DAT_5057_011e + 1;
    FUN_4ac8_1002(DAT_5057_011e);
  } while( true );
}

