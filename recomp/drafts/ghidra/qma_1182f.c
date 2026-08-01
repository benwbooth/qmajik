/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1f48_23af at 1f48:23af
 * Census entries: 1758:23AF
 */


/* WARNING: Instruction at (ram,0x00020a77) overlaps instruction at (ram,0x00020a76)
    */
/* WARNING: Type propagation algorithm not settling */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_1f48_23af(undefined4 param_1,int param_2,char param_3)

{
  byte *pbVar1;
  undefined2 *puVar2;
  undefined4 uVar3;
  int *piVar4;
  char cVar5;
  undefined1 uVar6;
  int iVar7;
  uint uVar8;
  int iVar9;
  int iVar10;
  byte bVar11;
  uint uVar12;
  uint uVar13;
  int iVar14;
  uint *puVar15;
  int *piVar16;
  int iVar17;
  undefined2 *puVar18;
  int unaff_SI;
  uint uVar19;
  uint unaff_DI;
  undefined2 uVar20;
  undefined2 uVar21;
  undefined2 uVar22;
  undefined2 unaff_SS;
  int *local_1a;
  undefined2 local_12;
  undefined4 *local_10;
  uint local_e;
  undefined1 local_c;
  undefined1 uStack_b;
  uint local_a;
  int local_8;
  undefined4 local_6;
  
  _local_1a = (int *)CONCAT22(unaff_DI,(int *)0x4fe3);
  piVar4 = _local_1a;
  uVar20 = (undefined2)((ulong)param_1 >> 0x10);
  iVar14 = (int)param_1;
  if ((*(byte *)(iVar14 + 0x2d) & 2) == 0) {
    local_e = 0;
    if ((*(int *)(iVar14 + 0x10) != 0 || *(int *)(iVar14 + 0x12) != 0) &&
       ((*(byte *)((int)*(undefined4 *)(iVar14 + 0x10) + 0x2d) & 0x80) != 0)) {
      FUN_141d_0abb();
    }
    iVar7 = FUN_174e_0573();
    if ((iVar7 < 0xb) && (*(int *)(iVar14 + 0x1c) != 0 || *(int *)(iVar14 + 0x1e) != 0)) {
      uVar21 = (undefined2)((ulong)DAT_50ac_000a >> 0x10);
      puVar15 = (uint *)((int)DAT_50ac_000a +
                        *(int *)((int)DAT_5057_0108 + (uint)*(byte *)(iVar14 + 0x2b) * 400 +
                                (uint)*(byte *)(iVar14 + 0x2c) * 8) * 4);
      uVar8 = puVar15[1];
      uVar13 = *puVar15;
      local_6 = CONCAT22(uVar8,uVar13);
      uVar12 = uVar8 | uVar13;
      if ((uVar12 != 0) && (*(byte *)(uVar13 + 0xb) < 0x32)) {
        uVar8 = FUN_141d_2648();
        uVar12 = uVar12 | uVar8;
        if ((((uVar12 == 0) && (iVar7 = FUN_141d_2648(), uVar12 == 0 && iVar7 == 0)) &&
            ((*(byte *)(iVar14 + 0x30) & 0x20) == 0)) && ((*(byte *)(iVar14 + 0x30) & 0x10) == 0)) {
          FUN_1af5_0cd1();
          FUN_227b_3935();
        }
      }
    }
    uVar8 = (uint)*(byte *)(iVar14 + 0x2b) -
            (uint)*(byte *)((int)*(undefined4 *)(iVar14 + 0x10) + 0x2b);
    uVar13 = (int)uVar8 >> 0xf;
    local_10 = (undefined4 *)((uVar8 ^ uVar13) - uVar13);
    uVar13 = (uint)*(byte *)(iVar14 + 0x2c) -
             (uint)*(byte *)((int)*(undefined4 *)(iVar14 + 0x10) + 0x2c);
    uVar8 = (int)uVar13 >> 0xf;
    if ((int)local_10 < (int)((uVar13 ^ uVar8) - uVar8)) {
      uVar13 = (uint)*(byte *)(iVar14 + 0x2c) -
               (uint)*(byte *)((int)*(undefined4 *)(iVar14 + 0x10) + 0x2c);
      uVar8 = (int)uVar13 >> 0xf;
      local_10 = (undefined4 *)((uVar13 ^ uVar8) - uVar8);
    }
    uVar13 = FUN_1f48_228e();
    if (*(int *)(iVar14 + 0x10) == 0 && *(int *)(iVar14 + 0x12) == 0) {
      iVar7 = 0;
      iVar9 = FUN_1f48_28b9();
      do {
        do {
          if (iVar9 == 0) {
            iVar7 = FUN_3bd6_2237();
            *(int *)(iVar14 + 0x24) = *(int *)(iVar14 + 0x24) + iVar7;
            return 1;
          }
          iVar10 = FUN_174e_0573();
          iVar10 = iVar10 + -1;
        } while (*(int *)(iVar10 * 6 + 0x35c8) != 0);
        uVar3 = *(undefined4 *)(iVar10 * 6 + 0x35c4);
        uVar21 = (undefined2)((ulong)uVar3 >> 0x10);
        iVar17 = (int)uVar3;
        if (*(int *)(iVar17 + 10) == 0) {
                    /* WARNING: Subroutine does not return */
          FUN_174e_030b();
        }
        puVar2 = (undefined2 *)(*(int *)(iVar17 + 10) * 4 + 0x16d1);
        local_e = (*(code *)*puVar2)();
        if ((local_e != 0) || (iVar9 == 1)) break;
        *(undefined2 *)(iVar10 * 6 + 0x35c8) = 1;
        iVar7 = iVar7 + 1;
      } while (iVar7 != iVar9);
    }
    else {
      if (((*(byte *)((int)*(undefined4 *)(iVar14 + 0x14) + 3) < 0xb) && (0x19 < (int)local_10)) ||
         ((uVar21 = (undefined2)((ulong)*(undefined4 *)(iVar14 + 0x14) >> 0x10),
          *(byte *)((int)*(undefined4 *)(iVar14 + 0x14) + 3) < 0x10 && (0x32 < (int)local_10))))
      goto LAB_1f48_28a2;
      local_c = 0;
      uStack_b = 0;
      if (uVar13 < 5) {
        piVar16 = (int *)(uVar13 * 2);
        local_1a = (int *)0x4fe3;
        switch(uVar13) {
        case 0:
          *(uint *)(&stack0x0d4a + unaff_SI) = *(uint *)(&stack0x0d4a + unaff_SI) | (uint)piVar16;
        case 2:
          FUN_1000_11c6();
          DAT_5057_0060 = 0;
          FUN_4625_0d4c();
          *(undefined1 *)((int)DAT_5057_013b + unaff_SI * 100 + unaff_DI * 2) = DAT_5057_0060;
          pbVar1 = (byte *)((int)DAT_5057_013b + unaff_SI * 100 + unaff_DI * 2 + 1);
          *pbVar1 = *pbVar1 | 1;
          if (*(int *)(local_6._2_2_ * 0x21 + 0x11) != 0) {
            puVar2 = (undefined2 *)(*(int *)(local_6._2_2_ * 0x21 + 0x11) * 4 + 0x16d1);
            uVar20 = (*(code *)*puVar2)();
            local_6 = CONCAT22(local_6._2_2_,uVar20);
          }
          break;
        case 1:
          in(uVar8);
          uVar20 = (undefined2)((ulong)DAT_50ac_000e >> 0x10);
          piVar16 = (int *)((int)DAT_50ac_000e + *(int *)(unaff_DI + *piVar16 * 8 + 2) * 4);
          if (*piVar16 != 0 || piVar16[1] != 0) {
            piVar16 = (int *)((ulong)DAT_5057_0108 >> 0x10);
            puVar18 = (undefined2 *)
                      ((int)DAT_50ac_000e +
                      *(int *)((int)DAT_5057_0108 + *piVar4 * 400 +
                               *(int *)CONCAT22(uVar13,piVar16) * 8 + 2) * 4);
            iVar14 = puVar18[1];
            uVar20 = *puVar18;
            uVar21 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
            iVar7 = (int)_DAT_5057_0143;
            *(int *)(iVar7 + 0x12) = iVar14;
            *(undefined2 *)(iVar7 + 0x10) = uVar20;
            for (iVar7 = 0; iVar7 < 0x4fe3; iVar7 = iVar7 + 1) {
              iVar9 = FUN_1f48_0c1d();
              local_c = (undefined1)iVar14;
              uStack_b = (undefined1)((uint)iVar14 >> 8);
              if (iVar9 != 0 || iVar14 != 0) {
                iVar10 = iVar14;
                iVar17 = FUN_174e_0573();
                if ((iVar17 < 0x33) && (iVar17 = FUN_141d_2648(), iVar10 != 0 || iVar17 != 0)) {
                  FUN_141d_2a22();
                }
                FUN_4625_1249();
                FUN_3f51_41f9();
                *(int *)(iVar9 + 0x24) = DAT_5057_011e + 2;
                uVar21 = (undefined2)((ulong)DAT_5057_0135 >> 0x10);
                uVar20 = *(undefined2 *)((int)DAT_5057_0135 + 0x10);
                uVar22 = (undefined2)(CONCAT13(uStack_b,CONCAT12(local_c,iVar9)) >> 0x10);
                *(undefined2 *)(iVar9 + 0x12) = *(undefined2 *)((int)DAT_5057_0135 + 0x12);
                *(undefined2 *)(iVar9 + 0x10) = uVar20;
                func_0x0002fb23();
                iVar10 = (int)DAT_5057_013f;
                piVar4 = (int *)CONCAT13(uStack_b,CONCAT12(local_c,iVar9));
                *(int *)(iVar9 + 2) = DAT_5057_013f._2_2_;
                *piVar4 = iVar10;
                if ((int)DAT_5057_013f != 0 || DAT_5057_013f._2_2_ != 0) {
                  uVar3 = *(undefined4 *)CONCAT13(uStack_b,CONCAT12(local_c,iVar9));
                  uVar20 = (undefined2)((ulong)uVar3 >> 0x10);
                  iVar10 = (int)uVar3;
                  *(int *)(iVar10 + 6) = iVar14;
                  *(int *)(iVar10 + 4) = iVar9;
                }
                DAT_5057_013f._0_2_ = iVar9;
                DAT_5057_013f._2_2_ = iVar14;
                FUN_1af5_1f73();
              }
            }
            return 1;
          }
                    /* WARNING: Subroutine does not return */
          FUN_174e_030b();
        case 3:
          *(byte *)((int)piVar16 + 0x2d) = *(byte *)((int)piVar16 + 0x2d) | 8;
          do {
            unaff_DI = unaff_DI << 1;
            local_1a = (int *)((int)local_1a + 1);
            while (0xf < local_1a) {
              uVar19 = 1;
              local_e = uVar8;
              for (uVar12 = 0; uVar12 < 0x10; uVar12 = uVar12 + 1) {
                if ((*(uint *)(uVar13 + 0x2a) & uVar19) != 0) {
                  local_e = (uint)((ulong)uVar12 * 6 >> 0x10);
                  FUN_2de8_1a2b();
                }
                uVar19 = uVar19 << 1;
              }
              uVar12 = 1;
              for (uVar8 = 0; uVar8 < 0x10; uVar8 = uVar8 + 1) {
                if ((*(uint *)(uVar13 + 0x2c) & uVar12) != 0) {
                  local_e = (uint)((ulong)uVar8 * 6 >> 0x10);
                  FUN_2de8_1a2b();
                }
                uVar12 = uVar12 << 1;
              }
              uVar12 = 0x800;
              for (uVar8 = 0xb; uVar8 < 0x10; uVar8 = uVar8 + 1) {
                if ((uVar8 != 0xc) && ((*(uint *)(uVar13 + 0x2e) & uVar12) != 0)) {
                  local_e = (uint)((ulong)uVar8 * 6 >> 0x10);
                  FUN_2de8_1a2b();
                }
                uVar12 = uVar12 << 1;
              }
              uVar12 = 1;
              for (uVar8 = 0; uVar8 < 6; uVar8 = uVar8 + 1) {
                if ((*(uint *)(uVar13 + 0x30) & uVar12) != 0) {
                  local_e = (uint)((ulong)uVar8 * 6 >> 0x10);
                  FUN_2de8_1a2b();
                }
                uVar12 = uVar12 << 1;
              }
              local_8 = local_8 + -1;
              if (local_8 < 0) {
                return CONCAT11(uStack_b,local_c);
              }
              local_10 = (undefined4 *)FUN_437f_00d1();
              if (CONCAT11(uStack_b,local_c) == 0 && local_a == 0) {
                local_c = SUB21(local_10,0);
                uStack_b = (undefined1)((uint)local_10 >> 8);
                *(undefined2 *)((int)local_10 + 0xe) = 0;
                *(undefined2 *)(local_10 + 3) = 0;
                *(undefined2 *)((int)local_10 + 2) = 0;
                *(undefined2 *)CONCAT22(local_e,local_10) = 0;
                *(undefined2 *)((int)local_10 + 6) = 0;
                *(undefined2 *)(local_10 + 1) = 0;
                local_a = local_e;
              }
              else {
                uVar20 = *(undefined2 *)CONCAT22(local_a,(undefined2 *)CONCAT11(uStack_b,local_c));
                *(undefined2 *)((int)local_10 + 2) = ((undefined2 *)CONCAT11(uStack_b,local_c))[1];
                *(undefined2 *)CONCAT22(local_e,local_10) = uVar20;
                *(uint *)((int)local_10 + 6) = local_a;
                *(uint *)(local_10 + 1) = CONCAT11(uStack_b,local_c);
                uVar3 = *(undefined4 *)CONCAT22(local_e,local_10);
                uVar20 = (undefined2)((ulong)uVar3 >> 0x10);
                iVar14 = (int)uVar3;
                *(uint *)(iVar14 + 6) = local_e;
                *(undefined2 *)(iVar14 + 4) = local_10;
                ((undefined2 *)CONCAT11(uStack_b,local_c))[1] = local_e;
                *(undefined4 **)CONCAT22(local_a,(undefined2 *)CONCAT11(uStack_b,local_c)) =
                     local_10;
              }
              *(byte *)(local_10 + 0xc) = *(byte *)(uVar13 + 0x21) & 0xfb;
              *(undefined2 *)((int)local_10 + 10) = 0;
              *(undefined2 *)(local_10 + 2) = 0;
              *(undefined1 *)((int)local_10 + 0x27) = (undefined1)param_1;
              *(undefined1 *)(undefined2 *)((int)local_10 + 0x26) = param_1._2_1_;
              *(undefined2 *)((int)local_10 + 0x12) = 0;
              *(undefined2 *)(local_10 + 4) = 0;
              *(undefined1 *)(undefined2 *)((int)local_10 + 0x2e) = *(undefined1 *)(uVar13 + 0x12);
              bVar11 = (byte)((uint)*(undefined2 *)(uVar13 + 0x30) >> 0xc);
              if (bVar11 == 10) {
                FUN_174e_0573();
                iVar14 = FUN_174e_0573();
                if (iVar14 < 6) {
                  *(undefined1 *)((int)local_10 + 0x2f) = 0;
                }
                else {
                  *(undefined1 *)((int)local_10 + 0x2f) = 6;
                }
              }
              else if (bVar11 == 9) {
                cVar5 = FUN_174e_0573();
                *(char *)((int)local_10 + 0x2f) = cVar5 + -1;
              }
              else {
                *(byte *)((int)local_10 + 0x2f) = bVar11;
              }
              if (*(int *)(uVar13 + 4) != 0 || *(int *)(uVar13 + 6) != 0) {
                if (param_2 < 0) {
                  iVar14 = func_0x0002fad1();
                  if (iVar14 == 0) {
                    param_2 = 0;
                  }
                  else {
                    param_2 = FUN_174e_0573();
                    param_2 = param_2 + -1;
                  }
                }
                FUN_141d_2521();
              }
              if ((*(uint *)(uVar13 + 0x2e) & 1) == 0) {
                cVar5 = FUN_174e_0573();
                *(char *)(local_10 + 10) = cVar5 + *(char *)(uVar13 + 0x15) + -1;
                if (*(byte *)(local_10 + 10) < 0x1f) {
                  uVar6 = *(undefined1 *)(local_10 + 10);
                }
                else {
                  uVar6 = 0x1e;
                }
                *(undefined1 *)(local_10 + 10) = uVar6;
                *(undefined1 *)((int)local_10 + 0x29) = *(undefined1 *)(uVar13 + 0x13);
                *(undefined1 *)(undefined2 *)((int)local_10 + 0x2a) = *(undefined1 *)(uVar13 + 0x14)
                ;
                uVar20 = FUN_141d_1753();
                *(undefined2 *)((int)local_10[5] + 0xe) = uVar20;
                *(undefined2 *)((int)local_10[5] + 0x10) = *(undefined2 *)((int)local_10[5] + 0xe);
                uVar8 = *(uint *)(uVar13 + 0x10);
                uVar20 = *(undefined2 *)(uVar13 + 0xe);
                uVar21 = (undefined2)((ulong)local_10[5] >> 0x10);
                iVar14 = (int)local_10[5];
                *(uint *)(iVar14 + 0x16) = uVar8;
                *(undefined2 *)(iVar14 + 0x14) = uVar20;
                *(undefined1 *)((int)local_10[5] + 0x19) = *(undefined1 *)(uVar13 + 0x16);
                *(undefined1 *)((int)local_10[5] + 0x18) = *(undefined1 *)((int)local_10[5] + 0x19);
                *(undefined1 *)((int)local_10[5] + 0x1a) = *(undefined1 *)(uVar13 + 0x20);
                *(undefined1 *)((int)local_10[5] + 0x1b) = *(undefined1 *)(uVar13 + 0x1f);
                *(undefined1 *)((int)local_10[5] + 6) = *(undefined1 *)(uVar13 + 0x17);
                *(undefined1 *)((int)local_10[5] + 7) = *(undefined1 *)(uVar13 + 0x19);
                *(undefined1 *)((int)local_10[5] + 8) = *(undefined1 *)(uVar13 + 0x1b);
                *(undefined1 *)((int)local_10[5] + 9) = *(undefined1 *)(uVar13 + 0x18);
                *(undefined1 *)((int)local_10[5] + 10) = *(undefined1 *)(uVar13 + 0x1a);
                *(undefined1 *)((int)local_10[5] + 0xb) = *(undefined1 *)(uVar13 + 0x1c);
                *(undefined1 *)((int)local_10[5] + 0xc) = *(undefined1 *)(uVar13 + 0x1d);
                *(undefined1 *)((int)local_10[5] + 0xd) = *(undefined1 *)(uVar13 + 0x1e);
              }
              else {
                if (*(char *)((int)local_10 + 0x27) == '\0') {
                  *(char *)(local_10 + 10) = param_3;
                }
                else {
                  cVar5 = FUN_174e_0573();
                  *(char *)(local_10 + 10) = cVar5 + param_3 + -1;
                }
                if (*(byte *)(local_10 + 10) < 0x1f) {
                  uVar6 = *(undefined1 *)(local_10 + 10);
                }
                else {
                  uVar6 = 0x1e;
                }
                *(undefined1 *)(local_10 + 10) = uVar6;
                *(char *)((int)local_10 + 0x29) =
                     (char)(((uint)*(byte *)(uVar13 + 0x13) * (*(byte *)(local_10 + 10) / 10)) / 4)
                     + *(char *)(uVar13 + 0x13);
                *(char *)((int)local_10 + 0x2a) =
                     (char)(((uint)*(byte *)(uVar13 + 0x14) * (*(byte *)(local_10 + 10) / 10)) / 4)
                     + *(char *)(uVar13 + 0x14);
                uVar20 = FUN_141d_1753();
                *(undefined2 *)((int)local_10[5] + 0xe) = uVar20;
                *(undefined2 *)((int)local_10[5] + 0x10) = *(undefined2 *)((int)local_10[5] + 0xe);
                uVar20 = *(undefined2 *)(uVar13 + 0xe);
                uVar21 = (undefined2)((ulong)local_10[5] >> 0x10);
                iVar14 = (int)local_10[5];
                *(undefined2 *)(iVar14 + 0x16) = *(undefined2 *)(uVar13 + 0x10);
                *(undefined2 *)(iVar14 + 0x14) = uVar20;
                if (*(char *)((int)local_10 + 0x27) == '\0') {
                  uVar8 = *(uint *)(uVar13 + 0xe);
                  uVar12 = (uint)*(byte *)(local_10 + 10) * 0xfa;
                  uVar20 = (undefined2)((ulong)local_10[5] >> 0x10);
                  iVar14 = (int)local_10[5];
                  *(int *)(iVar14 + 0x16) =
                       *(int *)(uVar13 + 0x10) + ((int)uVar12 >> 0xf) + (uint)CARRY2(uVar8,uVar12);
                  *(int *)(iVar14 + 0x14) = uVar8 + uVar12;
                  if (10 < *(byte *)(local_10 + 10)) {
                    FUN_141d_2521();
                  }
                  if (0x10 < *(byte *)(local_10 + 10)) {
                    *(byte *)((int)local_10 + 0x2d) = *(byte *)((int)local_10 + 0x2d) | 0x40;
                  }
                  if (0x14 < *(byte *)(local_10 + 10)) {
                    FUN_141d_2521();
                  }
                  if (0x19 < *(byte *)(local_10 + 10)) {
                    FUN_141d_2521();
                  }
                  if (DAT_5057_0120 < 0x14) {
                    *(undefined1 *)((int)local_10[5] + 0x19) = *(undefined1 *)(uVar13 + 0x16);
                  }
                  else if (DAT_5057_0120 < 0x32) {
                    cVar5 = FUN_174e_0573();
                    *(char *)((int)local_10[5] + 0x19) = cVar5 + '\x03';
                  }
                  else if (DAT_5057_0120 < 0x46) {
                    cVar5 = FUN_174e_0573();
                    *(char *)((int)local_10[5] + 0x19) = cVar5 + '\x02';
                  }
                  else {
                    uVar6 = FUN_174e_0573();
                    *(undefined1 *)((int)local_10[5] + 0x19) = uVar6;
                  }
                }
                else {
                  iVar14 = (uint)*(byte *)(uVar13 + 0x16) - *(byte *)(local_10 + 10) / 10;
                  if (iVar14 < 1) {
                    local_6._0_1_ = 1;
                  }
                  else {
                    local_6._0_1_ = (undefined1)iVar14;
                  }
                  *(undefined1 *)((int)local_10[5] + 0x19) = (undefined1)local_6;
                }
                *(undefined1 *)((int)local_10[5] + 0x18) = *(undefined1 *)((int)local_10[5] + 0x19);
                *(char *)((int)local_10[5] + 0x1a) =
                     *(char *)(uVar13 + 0x20) + *(char *)(local_10 + 10);
                *(undefined1 *)((int)local_10[5] + 0x1b) = *(undefined1 *)(uVar13 + 0x1f);
                *(char *)((int)local_10[5] + 6) =
                     *(char *)(uVar13 + 0x17) + *(byte *)(local_10 + 10) / 5;
                *(char *)((int)local_10[5] + 7) =
                     *(char *)(uVar13 + 0x19) + *(byte *)(local_10 + 10) / 5;
                *(char *)((int)local_10[5] + 8) =
                     *(char *)(uVar13 + 0x1b) + *(byte *)(local_10 + 10) / 5;
                *(char *)((int)local_10[5] + 9) =
                     *(char *)(uVar13 + 0x18) + *(byte *)(local_10 + 10) / 5;
                *(char *)((int)local_10[5] + 10) =
                     *(char *)(uVar13 + 0x1a) + *(byte *)(local_10 + 10) / 5;
                *(char *)((int)local_10[5] + 0xb) =
                     *(char *)(uVar13 + 0x1c) + *(byte *)(local_10 + 10) / 5;
                *(char *)((int)local_10[5] + 0xc) =
                     *(char *)(uVar13 + 0x1d) + *(char *)(local_10 + 10);
                bVar11 = *(char *)(uVar13 + 0x1e) + *(byte *)(local_10 + 10) / 5;
                uVar8 = (uint)bVar11;
                *(byte *)((int)local_10[5] + 0xd) = bVar11;
              }
              *(undefined1 *)local_10[5] = *(undefined1 *)((int)local_10[5] + 6);
              *(undefined1 *)((int)local_10[5] + 1) = *(undefined1 *)((int)local_10[5] + 7);
              *(undefined1 *)((int)local_10[5] + 2) = *(undefined1 *)((int)local_10[5] + 8);
              *(undefined1 *)((int)local_10[5] + 3) = *(undefined1 *)((int)local_10[5] + 9);
              *(undefined1 *)((int)local_10[5] + 4) = *(undefined1 *)((int)local_10[5] + 10);
              *(undefined1 *)((int)local_10[5] + 5) = *(undefined1 *)((int)local_10[5] + 0xb);
              uVar6 = FUN_141d_1753();
              *(undefined1 *)((int)local_10[5] + 0x12) = uVar6;
              *(undefined1 *)((int)local_10[5] + 0x13) = *(undefined1 *)((int)local_10[5] + 0x12);
              if ((*(uint *)(uVar13 + 0x2e) & 4) != 0) {
                uVar20 = FUN_437f_0424();
                *(uint *)((int)local_10 + 0x1e) = uVar8;
                *(undefined2 *)(local_10 + 7) = uVar20;
                FUN_1f48_2962();
              }
              uVar19 = 1;
              for (uVar12 = 0; uVar12 < 0x10; uVar12 = uVar12 + 1) {
                if ((*(uint *)(uVar13 + 0x22) & uVar19) != 0) {
                  uVar8 = (uint)((ulong)uVar12 * 6 >> 0x10);
                  FUN_2de8_1a2b();
                }
                uVar19 = uVar19 << 1;
              }
              uVar19 = 1;
              for (uVar12 = 0; uVar12 < 0x10; uVar12 = uVar12 + 1) {
                if ((*(uint *)(uVar13 + 0x24) & uVar19) != 0) {
                  uVar8 = (uint)((ulong)uVar12 * 6 >> 0x10);
                  FUN_2de8_1a2b();
                }
                uVar19 = uVar19 << 1;
              }
              uVar19 = 1;
              for (uVar12 = 0; uVar12 < 0x10; uVar12 = uVar12 + 1) {
                if ((*(uint *)(uVar13 + 0x26) & uVar19) != 0) {
                  if (uVar19 == 8) {
                    *(byte *)((int)local_10 + 0x2d) = *(byte *)((int)local_10 + 0x2d) | 0x40;
                  }
                  else if (uVar19 == 0x10) {
                    *(byte *)((int)local_10 + 0x2d) = *(byte *)((int)local_10 + 0x2d) | 0x20;
                  }
                  else {
                    uVar8 = (uint)((ulong)uVar12 * 6 >> 0x10);
                    FUN_2de8_1a2b();
                  }
                }
                uVar19 = uVar19 << 1;
              }
              unaff_DI = 1;
              local_1a = (int *)0x0;
            }
            if ((*(uint *)(uVar13 + 0x28) & unaff_DI) != 0) {
              if (unaff_DI == 0x1000) {
                *(byte *)((int)local_10 + 0x2d) = *(byte *)((int)local_10 + 0x2d) | 8;
              }
              else {
                uVar8 = (uint)(ZEXT24(local_1a) * 6 >> 0x10);
                FUN_2de8_1a2b();
              }
            }
          } while( true );
        case 4:
          unaff_SI = unaff_SI + 1;
        }
        if ((*(int *)(local_6._2_2_ * 0x21 + 0xf) != 0) &&
           (uVar20 = (undefined2)((ulong)DAT_50ac_000a >> 0x10),
           piVar16 = (int *)((int)DAT_50ac_000a +
                            *(int *)((int)DAT_5057_0108 + unaff_SI * 400 + unaff_DI * 8) * 4),
           piVar16[1] != 0 || *piVar16 != 0)) {
          puVar2 = (undefined2 *)(*(int *)(local_6._2_2_ * 0x21 + 0xf) * 4 + 0x16d1);
          uVar20 = (*(code *)*puVar2)();
          local_6 = CONCAT22(local_6._2_2_,uVar20);
        }
        if (*(int *)(local_6._2_2_ * 0x21 + 0x13) != 0) {
          puVar2 = (undefined2 *)(*(int *)(local_6._2_2_ * 0x21 + 0x13) * 4 + 0x16d1);
          uVar8 = (*(code *)*puVar2)();
          local_6 = (ulong)uVar8;
        }
        return (undefined2)local_6;
      }
    }
    if (local_e != 0) {
      return 1;
    }
  }
LAB_1f48_28a2:
  FUN_3844_0008();
  return 1;
}

