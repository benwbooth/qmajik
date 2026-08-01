/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_4ac8_00da at 4ac8:00da
 * Census entries: 42D8:00DA
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_4ac8_00da(void)

{
  int *piVar1;
  byte *pbVar2;
  undefined4 *puVar3;
  bool bVar4;
  int iVar5;
  int iVar6;
  undefined4 *puVar7;
  int iVar8;
  undefined4 *puVar9;
  uint uVar10;
  undefined2 uVar11;
  undefined2 unaff_SS;
  bool bVar12;
  undefined2 uVar13;
  uint *local_1a;
  uint *local_16;
  uint local_12;
  uint local_10;
  int local_e;
  int local_c;
  undefined4 local_a;
  undefined4 *local_6;
  
  uVar13 = 0x4fe3;
  for (uVar10 = 0; (int)uVar10 < 9; uVar10 = uVar10 + 1) {
    if (uVar10 != DAT_62bd_0040) {
      piVar1 = (int *)(uVar10 * 6 + 0xe);
      *piVar1 = *piVar1 + -1;
      if (*(int *)(uVar10 * 6 + 0xe) < 0) {
        uVar11 = 0;
      }
      else {
        uVar11 = *(undefined2 *)(uVar10 * 6 + 0xe);
      }
      *(undefined2 *)(uVar10 * 6 + 0xe) = uVar11;
    }
  }
  iVar8 = (int)((ulong)DAT_62bd_0040 * 6 >> 0x10);
  iVar6 = *(int *)((int)((ulong)DAT_62bd_0040 * 6) + 0xe);
  bVar12 = *(byte *)((int)_DAT_5057_0143 + 0x2f) == DAT_62bd_0040;
  iVar5 = FUN_174e_0573(0x14,0x4fe3);
  if (iVar5 < 0xb) {
    uVar11 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
    iVar5 = (int)_DAT_5057_0143;
    if (((((*(char *)(iVar5 + 0x26) == '\x06') || (*(char *)(iVar5 + 0x26) == '\f')) ||
         (*(char *)(iVar5 + 0x26) == '\x0e')) ||
        ((*(char *)(iVar5 + 0x26) == '\x0f' || (*(char *)(iVar5 + 0x26) == '\x14')))) ||
       ((*(char *)(iVar5 + 0x26) == '\x16' || (*(char *)(iVar5 + 0x26) == '\x17')))) {
      if (bVar12) {
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b(0xe5,0x62bd);
      }
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0xfb,0x62bd);
    }
  }
  if (bVar12) {
    if ((iVar6 < 5) && (iVar5 = FUN_174e_0573(0x14,uVar13), iVar5 < 6)) {
      FUN_4625_1249(0x10);
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x119,0x62bd);
    }
    if (0x32 < iVar6) {
      FUN_4625_1249(0x10);
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x119,0x62bd);
    }
    if ((0x3c < iVar6) && (iVar5 = FUN_174e_0573(0x14,uVar13), iVar5 < 0xb)) {
      uVar11 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
      iVar5 = (int)_DAT_5057_0143;
      if ((*(byte *)(iVar5 + 0x30) & 0x80) != 0) {
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b(0x16d,0x62bd);
      }
      local_e = FUN_141d_2648(*(undefined2 *)(iVar5 + 8),*(undefined2 *)(iVar5 + 10),0x30);
      local_c = iVar8;
      if (iVar8 != 0 || local_e != 0) {
        FUN_141d_2a22(DAT_5057_0143,DAT_5057_0145,local_e,iVar8);
      }
      iVar8 = (int)((ulong)DAT_62bd_0040 * 6 >> 0x10);
      *(undefined2 *)((int)((ulong)DAT_62bd_0040 * 6) + 0xe) = 0x32;
    }
    if ((0x46 < iVar6) && (iVar5 = FUN_174e_0573(0x14,uVar13), iVar5 < 0xb)) {
      local_e = FUN_31b3_00f9(0x804c,0,*(undefined1 *)((int)_DAT_5057_0143 + 0x28),0,0);
      uVar11 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
      pbVar2 = (byte *)((int)DAT_5057_013b + (uint)*(byte *)((int)_DAT_5057_0143 + 0x2b) * 100 +
                        (uint)*(byte *)((int)_DAT_5057_0143 + 0x2c) * 2 + 1);
      *pbVar2 = *pbVar2 | 2;
      uVar11 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
      local_c = iVar8;
      FUN_2de8_21f1(*(undefined1 *)((int)_DAT_5057_0143 + 0x2b),
                    *(undefined1 *)((int)_DAT_5057_0143 + 0x2c),local_e,iVar8);
      FUN_437f_0767(local_e,local_c);
    }
    if ((0x50 < iVar6) && (iVar5 = FUN_174e_0573(0x14,uVar13), iVar5 < 0xb)) {
      FUN_4625_1249(0x10);
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x119,0x62bd);
    }
    if (0x5f < iVar6) {
      iVar5 = FUN_174e_0573(0x32);
      if (iVar5 < 0x1a) {
        uVar13 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
        iVar6 = (int)_DAT_5057_0143;
        FUN_1d01_172c(*(undefined1 *)(iVar6 + 0x28),*(byte *)(iVar6 + 0x28) / 4 + 1,
                      *(undefined1 *)(iVar6 + 0x2b),*(undefined1 *)(iVar6 + 0x2c));
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b(0x199,0x62bd);
      }
      *(undefined2 *)(DAT_62bd_0040 * 6 + 0xe) = 0x32;
    }
  }
  if (!bVar12) {
    if ((iVar6 < 0x14) && (iVar5 = FUN_174e_0573(0x14,uVar13), iVar5 < 0xf)) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x1b9,0x62bd);
    }
    if ((iVar6 < 5) && (iVar6 = FUN_174e_0573(0x14,uVar13), iVar6 < 0xf)) {
      iVar6 = DAT_5057_0120 % 3;
      puVar7 = (undefined4 *)FUN_1f48_0c1d(0xffff,0xffff,0xffff,DAT_5057_0120 / 3 + 1);
      local_a = (undefined4 *)CONCAT22(iVar6,puVar7);
      if (puVar7 != (undefined4 *)0x0 || iVar6 != 0) {
        *(byte *)(puVar7 + 0xc) = *(byte *)(puVar7 + 0xc) & 0xfe;
        *(byte *)(puVar7 + 0xc) = *(byte *)(puVar7 + 0xc) | 2;
        uVar13 = DAT_5057_0143;
        *(undefined2 *)((int)puVar7 + 0x12) = DAT_5057_0145;
        *(undefined2 *)(puVar7 + 4) = uVar13;
        *(byte *)((int)puVar7 + 0x2d) = *(byte *)((int)puVar7 + 0x2d) | 1;
        _local_1a = (uint *)CONCAT22(unaff_SS,&local_12);
        _local_16 = (uint *)CONCAT22(unaff_SS,&local_10);
        *_local_1a = (uint)*(byte *)((int)_DAT_5057_0143 + 0x2b);
        *_local_16 = (uint)*(byte *)((int)_DAT_5057_0143 + 0x2c);
        FUN_1f48_06a3(&local_12,unaff_SS,&local_10,unaff_SS);
        FUN_1af5_1f73(*_local_1a,*_local_16,(undefined4 *)local_a,local_a._2_2_);
        uVar13 = (undefined2)((ulong)local_a >> 0x10);
        puVar9 = (undefined4 *)local_a;
        *(int *)(puVar9 + 9) = DAT_5057_011e + 1;
        local_6 = local_a;
        iVar6 = DAT_5057_013f._2_2_;
        puVar7 = (undefined4 *)DAT_5057_013f;
        *(int *)((int)puVar9 + 2) = DAT_5057_013f._2_2_;
        *(undefined4 **)local_a = puVar7;
        if ((undefined4 *)DAT_5057_013f != (undefined4 *)0x0 || iVar6 != 0) {
          uVar11 = (undefined2)((ulong)*local_a >> 0x10);
          iVar6 = (int)*local_a;
          *(undefined2 *)(iVar6 + 6) = uVar13;
          *(undefined2 *)(iVar6 + 4) = puVar9;
        }
        DAT_5057_013f = local_a;
        FUN_4625_1249(0x10);
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b(0x119,0x62bd);
      }
    }
  }
  iVar6 = FUN_174e_0573(9,uVar13);
  DAT_62bd_0040 = iVar6 + -1;
  if (2 < DAT_5057_0120) {
    iVar6 = 0;
    puVar3 = DAT_5057_013f;
    while( true ) {
      local_a._0_2_ = (undefined4 *)puVar3;
      local_a._2_2_ = (int)((ulong)puVar3 >> 0x10);
      bVar12 = (undefined4 *)local_a == (undefined4 *)0x0;
      bVar4 = local_a._2_2_ == 0;
      local_a = puVar3;
      if (bVar12 && bVar4) break;
      iVar6 = iVar6 + 1;
      puVar3 = (undefined4 *)*puVar3;
    }
    for (; iVar6 < 0x1e; iVar6 = iVar6 + 1) {
      iVar5 = FUN_174e_0573(0x32);
      if (iVar5 < 0x1a) {
        iVar5 = DAT_5057_0120 % 3;
        puVar7 = (undefined4 *)FUN_1f48_0c1d(0xffff,0xffff,0xffff,DAT_5057_0120 / 3 + 1);
        local_a = (undefined4 *)CONCAT22(iVar5,puVar7);
        if (puVar7 != (undefined4 *)0x0 || iVar5 != 0) {
          *(byte *)((int)puVar7 + 0x2d) = *(byte *)((int)puVar7 + 0x2d) | 1;
          *(int *)(puVar7 + 9) = DAT_5057_011e + 1;
          iVar8 = DAT_5057_013f._2_2_;
          puVar9 = (undefined4 *)DAT_5057_013f;
          *(int *)((int)puVar7 + 2) = DAT_5057_013f._2_2_;
          *(undefined4 **)local_a = puVar9;
          if ((undefined4 *)DAT_5057_013f != (undefined4 *)0x0 || iVar8 != 0) {
            uVar13 = (undefined2)((ulong)*local_a >> 0x10);
            iVar8 = (int)*local_a;
            *(int *)(iVar8 + 6) = iVar5;
            *(undefined2 *)(iVar8 + 4) = puVar7;
          }
          DAT_5057_013f = (undefined4 *)CONCAT22(iVar5,puVar7);
          FUN_1af5_1f73(0,0,puVar7,iVar5);
          uVar13 = (undefined2)((ulong)local_a >> 0x10);
          uVar11 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
          iVar8 = FUN_141d_0ea1(*(undefined1 *)((int)_DAT_5057_0143 + 0x2b),
                                *(undefined1 *)((int)_DAT_5057_0143 + 0x2c),
                                *(undefined1 *)((int)(undefined4 *)local_a + 0x2b),
                                *(undefined1 *)((undefined4 *)local_a + 0xb));
          if (iVar5 != 0 || iVar8 != 0) {
            FUN_4625_1249(0xd);
          }
        }
      }
    }
  }
  return 0;
}

