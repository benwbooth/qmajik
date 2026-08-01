/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_174e_2997 at 174e:2997
 * Census entries: 0F5E:2997
 */


/* WARNING: Instruction at (ram,0x00015cea) overlaps instruction at (ram,0x00015ce9)
    */
/* WARNING: Control flow encountered bad instruction data */
/* WARNING: Unable to track spacebase fully for stack */
/* WARNING: Removing unreachable block (ram,0x0001e896) */
/* WARNING: Removing unreachable block (ram,0x0001e8b4) */
/* WARNING: Removing unreachable block (ram,0x0001e8a9) */
/* WARNING: Removing unreachable block (ram,0x0000fff5) */

int * __cdecl16far FUN_174e_2997(char *param_1,undefined4 param_2,int param_3,int param_4)

{
  byte *pbVar1;
  int *piVar2;
  code *pcVar3;
  int *piVar4;
  undefined4 *puVar5;
  long lVar6;
  char *pcVar7;
  char cVar8;
  int iVar9;
  char *pcVar10;
  int *piVar11;
  int iVar12;
  undefined2 extraout_DX;
  undefined2 extraout_DX_00;
  int in_DX;
  uint uVar13;
  int iVar14;
  uint uVar15;
  int unaff_SI;
  int *piVar16;
  int unaff_DI;
  uint uVar17;
  int unaff_ES;
  undefined2 uVar18;
  undefined2 uVar19;
  int unaff_SS;
  char *pcVar20;
  char *pcVar21;
  undefined4 uVar22;
  undefined2 uVar23;
  uint uVar24;
  int local_c98;
  char *pcStack_c96;
  char *pcStack_c94;
  undefined2 uStack_c92;
  char *pcStack_c90;
  undefined1 *puStack_c8e;
  int local_978 [400];
  int local_658;
  int local_656;
  int local_654;
  int local_652;
  int local_650;
  int local_64e;
  int local_64c;
  int local_64a;
  int local_648;
  int local_646;
  int local_644;
  int local_642 [400];
  int local_322 [378];
  undefined4 uStack_2e;
  undefined4 uStack_26;
  int *piStack_22;
  int iStack_1e;
  char *pcStack_1c;
  undefined4 uStack_1a;
  int iStack_16;
  uint uStack_14;
  undefined4 uStack_e;
  undefined4 uStack_a;
  undefined4 uStack_6;
  
  uVar24 = 0x4fe3;
  pcVar21 = (char *)s_stiletto_50ae_43ed + 2;
  pcVar20 = (char *)s_stiletto_50ae_43ed + 2;
  FUN_174e_22e6();
  DAT_509f_0046 = 0;
  iVar9 = FUN_174e_0573();
  pcVar10 = (char *)(iVar9 + -1);
  pcVar7 = (char *)param_1;
  if (pcVar10 < (char *)s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004) {
    iVar14 = (int)pcVar10 * 2;
    switch(pcVar10) {
    case (char *)0x1:
      iVar9 = iVar9 + 1;
      do {
        if (*(int *)((int)DAT_5057_0108 + (int)(pcVar10 + iVar9) * 400 +
                     (param_1._2_2_ - unaff_DI) * 8 + 6) == 2) {
          uStack_6 = CONCAT22(1,(uint)uStack_6);
        }
        FUN_1af5_0a63();
        do {
          iVar14 = FUN_174e_2374();
          if (iVar14 != 0) {
            if (*(int *)((int)DAT_5057_0108 + ((int)(char *)param_1 - iVar9) * 400 +
                         (param_1._2_2_ - unaff_DI) * 8 + 6) == 2) {
              uStack_6 = CONCAT22(1,(uint)uStack_6);
            }
            FUN_1af5_0a63();
          }
          do {
            unaff_DI = unaff_DI + 1;
            while (uStack_a._2_2_ < unaff_DI) {
              iVar9 = iVar9 + 1;
              if (uStack_a._2_2_ < iVar9) {
                if ((((uint)uStack_6 == 1) && (iVar9 < uStack_a._2_2_)) &&
                   (unaff_DI < uStack_a._2_2_)) {
                  iVar9 = FUN_174e_2374();
                  if ((iVar9 != 0) && (iVar9 = FUN_4eff_001e(), iVar9 % 10 < 1)) {
                    FUN_1af5_0afe();
                  }
                  iVar9 = FUN_174e_2374();
                  if ((iVar9 != 0) && (iVar9 = FUN_4eff_001e(), iVar9 % 10 < 1)) {
                    FUN_1af5_0afe();
                  }
                  iVar9 = FUN_174e_2374();
                  if ((iVar9 != 0) && (iVar9 = FUN_4eff_001e(), iVar9 % 10 < 1)) {
                    FUN_1af5_0afe();
                  }
                  iVar9 = FUN_174e_2374();
                  if ((iVar9 != 0) && (iVar9 = FUN_4eff_001e(), iVar9 % 10 < 1)) {
                    FUN_1af5_0afe();
                  }
                }
                return uStack_6._2_2_;
              }
              unaff_DI = 0;
            }
          } while (uStack_a._2_2_ * uStack_a._2_2_ < iVar9 * iVar9 + unaff_DI * unaff_DI);
          iVar14 = FUN_174e_2374();
          if (iVar14 != 0) {
            if (*(int *)((int)DAT_5057_0108 + (int)((char *)param_1 + iVar9) * 400 +
                         (param_1._2_2_ + unaff_DI) * 8 + 6) == 2) {
              uStack_6 = CONCAT22(1,(uint)uStack_6);
            }
            FUN_1af5_0a63();
          }
          iVar14 = FUN_174e_2374();
          if (iVar14 != 0) {
            if (*(int *)((int)DAT_5057_0108 + ((int)(char *)param_1 - iVar9) * 400 +
                         (param_1._2_2_ + unaff_DI) * 8 + 6) == 2) {
              uStack_6 = CONCAT22(1,(uint)uStack_6);
            }
            FUN_1af5_0a63();
          }
          iVar14 = FUN_174e_2374();
          pcVar10 = (char *)param_1;
        } while (iVar14 == 0);
      } while( true );
    case (char *)0x2:
      do {
        *(undefined2 *)(iVar14 + 6) = 2;
        do {
          unaff_DI = unaff_DI + 1;
          while (0x31 < unaff_DI) {
            iVar9 = iVar9 + 1;
            if (99 < iVar9) {
              return (int *)0x0;
            }
            unaff_DI = 0;
          }
          unaff_ES = (int)((ulong)DAT_5057_0108 >> 0x10);
        } while (*(int *)((int)DAT_5057_0108 + iVar9 * 400 + unaff_DI * 8 + 6) != 6);
        iVar14 = (int)DAT_5057_0108 + iVar9 * 400 + unaff_DI * 8;
      } while( true );
    case (char *)0x3:
      uVar23 = (undefined2)((ulong)uRam000509fa >> 0x10);
      piVar11 = (int *)((int)uRam000509fa +
                       *(int *)((int)DAT_5057_0108 + (int)(char *)param_1 * 400 + param_1._2_2_ * 8)
                       * 4);
      piVar11[1] = param_2._2_2_;
      *piVar11 = (int)param_2;
      uVar23 = (undefined2)((ulong)uStack_a >> 0x10);
      ((uint *)uStack_a)[1] = (uint)uStack_6._2_2_;
      *uStack_a = (uint)uStack_6;
      *(undefined2 *)((uint)uStack_6 + 6) = uVar23;
      *(undefined2 *)((uint)uStack_6 + 4) = (uint *)uStack_a;
      FUN_141d_3223();
      return (int *)0x0;
    }
switchD_1000_9ea7_caseD_0:
    pcVar3 = (code *)swi(0x21);
    iRam00050bb2 = in_DX;
    uVar22 = (*pcVar3)();
    uVar23 = DAT_509f_002c;
    iVar14 = iRam000509f2;
    pcVar20 = (char *)((ulong)uVar22 >> 0x10);
    *(undefined2 *)&DAT_4fe3_007d = (int)uVar22;
    *(int *)&DAT_4fe3_007b = unaff_ES;
    *(undefined2 *)&DAT_4fe3_0077 = uVar23;
    *(int *)&DAT_4fe3_0091 = iVar14;
    *(undefined2 *)&DAT_4fe3_0081 = 0xffff;
    FUN_1000_0125();
    piVar4 = (int *)*(undefined4 *)&DAT_4fe3_0075;
    uVar23 = (undefined2)((ulong)piVar4 >> 0x10);
    piVar16 = (int *)piVar4;
    uVar24 = 0x7fff;
    piVar11 = piVar16;
    do {
      if (((*piVar11 == 0x3738) && (iVar12 = piVar11[1], (char)iVar12 == '=')) &&
         (*(int *)&DAT_4fe3_0081 = *(int *)&DAT_4fe3_0081 + 1,
         ((byte)((uint)iVar12 >> 8) & 0xdf) == 0x59)) {
        *(int *)&DAT_4fe3_0081 = *(int *)&DAT_4fe3_0081 + 1;
      }
      do {
        if (uVar24 == 0) break;
        uVar24 = uVar24 - 1;
        piVar2 = piVar11;
        piVar11 = (int *)((int)piVar11 + 1);
      } while ((char)piVar4 != (char)*piVar2);
      if (uVar24 == 0) goto LAB_1000_00a0;
      piVar16 = (int *)((int)piVar16 + 1);
    } while ((char)*piVar11 != (char)piVar4);
    *(int *)&DAT_4fe3_0075 = -(uVar24 | 0x8000);
    *(uint *)&DAT_4fe3_0079 = (int)piVar16 * 4 + 0x10U & 0xfff0;
    if (DAT_62ff_000a < 0x200) {
      DAT_62ff_000a = 0x200;
    }
    uVar23 = 4;
    uVar17 = (DAT_62ff_000a >> 4) + 1;
    in_DX = unaff_SS;
    if (uVar17 <= (uint)(iVar14 - unaff_SS)) {
LAB_1000_00a3:
      in_DX = uVar17 + in_DX;
      *(int *)&DAT_4fe3_0089 = in_DX;
      *(int *)&DAT_4fe3_008d = in_DX;
      uVar15 = in_DX - *(int *)&DAT_4fe3_007b;
      pcVar3 = (code *)swi(0x21);
      (*pcVar3)();
      *(undefined2 *)((unaff_SI << ((byte)uVar23 & 0x1f)) + -2) = 0x1000;
      (*(code *)*(undefined2 *)&DAT_4fe3_0734)();
      FUN_1000_3da8();
      FUN_1000_3ea6();
      pcVar3 = (code *)swi(0x1a);
      (*pcVar3)();
      *(undefined2 *)&DAT_4fe3_0083 = extraout_DX_00;
      *(undefined2 *)&DAT_4fe3_0085 = uVar23;
      local_c98 = 0x1000;
      (*(code *)*(undefined2 *)&DAT_4fe3_0738)();
      local_c98 = *(int *)&DAT_4fe3_0073;
      uVar24 = *(uint *)&DAT_4fe3_006d;
      FUN_141d_0003();
      FUN_4c30_0016();
      FUN_1000_0168();
      (*pcRam00000736)();
      pcVar3 = (code *)swi(0x21);
      (*pcVar3)();
      pcVar21 = (char *)0x0;
      FUN_1000_01a2();
switchD_1000_a113_caseD_0:
      cVar8 = FUN_1000_0103();
      *(char *)(uVar15 + iVar9) = *(char *)(uVar15 + iVar9) + cVar8;
      piVar11 = (int *)&DAT_4fe3_040a;
      *(undefined1 *)&DAT_4fe3_040a = 0;
      do {
        piVar11 = (int *)((int)piVar11 + -1);
        *(char *)piVar11 = (char)((ulong)uVar24 % 10) + '0';
        uVar24 = uVar24 / 10;
      } while (uVar24 != 0);
      return piVar11;
    }
LAB_1000_00a0:
    piVar11 = (int *)FUN_1000_01aa();
    return piVar11;
  }
  local_646 = 5;
  local_644 = 8;
  for (iVar9 = 0; iVar9 < local_646; iVar9 = iVar9 + 1) {
    for (iVar14 = 0; iVar14 < local_644; iVar14 = iVar14 + 1) {
      local_978[iVar14 + iVar9 * 0x14] = 0;
      (&local_c98)[iVar14 + iVar9 * 0x14] = 0;
    }
  }
  local_658 = FUN_174e_05ad();
  for (iVar9 = 0; iVar9 < local_658; iVar9 = iVar9 + 1) {
    iVar14 = FUN_4eff_001e();
    iVar14 = iVar14 % local_646;
    iVar12 = FUN_4eff_001e();
    (&local_c98)[iVar12 % local_644 + iVar14 * 0x14] = 1;
  }
  local_658 = 0;
  for (iVar9 = 0; iVar9 < local_646; iVar9 = iVar9 + 1) {
    for (uVar17 = 0; (int)uVar17 < local_644; uVar17 = uVar17 + 1) {
      if ((&local_c98)[uVar17 + iVar9 * 0x14] == 1) {
        local_642[local_658] = iVar9 * 9;
        if (local_642[local_658] < 0x2d) {
          iVar14 = local_642[local_658];
        }
        else {
          iVar14 = 0x2c;
        }
        local_642[local_658] = iVar14;
        if (local_642[local_658] < 7) {
          local_652 = 6;
        }
        else {
          local_652 = local_642[local_658];
        }
        local_642[local_658] = local_652;
        local_322[local_658] = uVar17 * 0xd;
        if (local_322[local_658] < 0x5f) {
          iVar14 = local_322[local_658];
        }
        else {
          iVar14 = 0x5e;
        }
        local_322[local_658] = iVar14;
        if (local_322[local_658] < 7) {
          local_654 = 6;
        }
        else {
          local_654 = local_322[local_658];
        }
        in_DX = local_658 * 2;
        local_322[local_658] = local_654;
        uVar23 = 9;
        local_656 = FUN_174e_0573();
        piVar11 = (int *)(local_656 + -1);
        if (piVar11 < (char *)s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004 + 5) {
          uVar15 = (int)piVar11 * 2;
          uVar19 = 0x1000;
          switch(piVar11) {
          case (int *)0x0:
            goto switchD_1000_a113_caseD_0;
          case (int *)0x1:
            if ((*(uint *)(uVar15 + 0x1f) & 0x8000) == 0) {
              while ((((int *)uStack_e)[8] & 1U) != 0) {
                uStack_e = *(int **)uStack_e;
              }
            }
            else {
              while ((*uStack_e != 0 || ((int *)uStack_e)[1] != 0 &&
                     ((*(uint *)((int)*(undefined4 *)uStack_e + 0x10) & 0x10) != 0))) {
                do {
                  uStack_e = *(int **)uStack_e;
                } while ((((int *)uStack_e)[8] & 1U) != 0);
              }
            }
            uVar23 = (undefined2)((ulong)uStack_e >> 0x10);
            piVar11 = (int *)uStack_e;
            if (*uStack_e != 0 || piVar11[1] != 0) {
              uVar19 = *(undefined2 *)((char *)param_1 + 4);
              uVar18 = (undefined2)((ulong)*(undefined4 *)uStack_e >> 0x10);
              iVar9 = (int)*(undefined4 *)uStack_e;
              *(undefined2 *)(iVar9 + 6) = *(undefined2 *)((char *)param_1 + 6);
              *(undefined2 *)(iVar9 + 4) = uVar19;
            }
            uVar19 = (undefined2)((ulong)DAT_5057_0108 >> 0x10);
            uVar18 = (undefined2)((ulong)uRam000509fa >> 0x10);
            piVar16 = (int *)((int)uRam000509fa +
                             *(int *)((int)DAT_5057_0108 + (uint)(byte)((char *)param_1)[0xd] * 400
                                     + (uint)(byte)((char *)param_1)[0xe] * 8) * 4);
            if ((piVar16[1] == param_1._2_2_) && ((char *)*piVar16 == (char *)param_1)) {
              iVar9 = *uStack_e;
              piVar16 = (int *)((int)uRam000509fa +
                               *(int *)((int)DAT_5057_0108 +
                                        (uint)(byte)((char *)param_1)[0xd] * 400 +
                                       (uint)(byte)((char *)param_1)[0xe] * 8) * 4);
              piVar16[1] = piVar11[1];
              *piVar16 = iVar9;
              if (*uStack_e == 0 && piVar11[1] == 0) {
                *(undefined2 *)
                 ((int)DAT_5057_0108 + (uint)(byte)((char *)param_1)[0xd] * 400 +
                 (uint)(byte)((char *)param_1)[0xe] * 8) = 0;
              }
            }
            if (*(int *)((char *)param_1 + 4) != 0 || *(int *)((char *)param_1 + 6) != 0) {
              iVar9 = *uStack_e;
              piVar4 = *(int **)((char *)param_1 + 4);
              ((int *)piVar4)[1] = piVar11[1];
              *piVar4 = iVar9;
            }
            piVar11[1] = 0;
            *uStack_e = 0;
            ((char *)param_1 + 6)[0] = '\0';
            ((char *)param_1 + 6)[1] = '\0';
            ((char *)param_1 + 4)[0] = '\0';
            ((char *)param_1 + 4)[1] = '\0';
            uStack_e = (int *)param_1;
            while( true ) {
              if ((char *)uStack_e == (char *)0x0 && uStack_e._2_2_ == 0) break;
              ((char *)uStack_e)[0xd] = '\0';
              ((char *)uStack_e)[0xe] = '\0';
              uStack_e = *(int **)uStack_e;
            }
            return (int *)0x0;
          case (int *)0x2:
            piVar4 = (int *)(CONCAT11((char)(uVar15 >> 8) + '\t',(char)uVar15) + iVar9);
            *piVar4 = *piVar4 + -1;
            unaff_ES = unaff_SS;
            goto switchD_1000_9ea7_caseD_0;
          case (int *)0x3:
            return piVar11;
          case (int *)0x4:
            return piVar11;
          case (int *)0x6:
            goto LAB_1000_00a3;
          case (int *)0x7:
            *(uint *)(&stack0x0d4a + iVar9) = *(uint *)(&stack0x0d4a + iVar9) | uVar15;
            while( true ) {
              puStack_c8e = (undefined1 *)
                            ((*(int *)0x9a9 * unaff_SI) / 2 + (DAT_6194_09a9 / 2 + 5) * 2);
              pcStack_c90 = (char *)(DAT_6194_0993 << 5);
              pcStack_c94 = (char *)s_lockpick_50ae_5075 + 7;
              uStack_c92 = uVar19;
              FUN_1000_11c6();
              iVar9 = (unaff_SI + 1) * 4;
              puStack_c8e = (undefined1 *)*(undefined2 *)(iVar9 + 0x70);
              pcStack_c90 = (char *)*(undefined2 *)(iVar9 + 0x6e);
              uStack_c92 = DAT_6194_099d;
              pcStack_c94 = (char *)0x1000;
              pcStack_c96 = (char *)s_overcoat_50ae_5097 + 5;
              FUN_4625_0d4c();
              unaff_SI = unaff_SI + 2;
              if (0x23 < unaff_SI) break;
              puStack_c8e = (undefined1 *)
                            ((DAT_6194_09a9 * unaff_SI) / 2 + (DAT_6194_09a9 / 2 + 5) * 2);
              pcStack_c90 = (char *)(DAT_6194_0993 * 6);
              uStack_c92 = 0x4625;
              pcStack_c94 = (char *)s_grey_orb_50ae_501e + 2;
              FUN_1000_11c6();
              puStack_c8e = (undefined1 *)*(undefined2 *)(unaff_SI * 4 + 0x70);
              pcStack_c90 = (char *)*(undefined2 *)(unaff_SI * 4 + 0x6e);
              uStack_c92 = DAT_6194_099d;
              pcStack_c94 = (char *)0x1000;
              uVar19 = 0x4625;
              pcStack_c96 = (char *)s_vaporous_orb_50ae_503d + 2;
              FUN_4625_0d4c();
              puStack_c8e = (undefined1 *)0x6194;
            }
            puStack_c8e = (undefined1 *)((DAT_6194_09a9 / 2 + 5) * 0x15);
            pcStack_c90 = (char *)(DAT_6194_0993 * 0x14);
            uStack_c92 = 0x4625;
            pcStack_c94 = (char *)s_room_floor_50ae_50cb + 10;
            FUN_1000_11c6();
            puStack_c8e = (undefined1 *)0x1000;
            pcStack_c90 = (char *)s_boundry_wall_50ae_50db + 1;
            FUN_4874_0638();
            puStack_c8e = (undefined1 *)&DAT_50ae_3bc4;
            pcStack_c90 = (char *)s_boundry_wall_50ae_50db + 6;
            FUN_4625_1e68();
            puStack_c8e = (undefined1 *)0x4625;
            pcStack_c90 = (char *)s_boundry_wall_50ae_50db + 0xb;
            FUN_1000_109d();
            puStack_c8e = (undefined1 *)0x1000;
            pcStack_c90 = (char *)s_low_wall_50ae_50e8 + 3;
            FUN_4625_0f4d();
            puStack_c8e = (undefined1 *)0x1;
            pcStack_c90 = (char *)uRam00050b06;
            uStack_c92 = uRam00050b04;
            pcStack_c94 = (char *)0x4625;
            pcStack_c96 = (char *)s_pile_of_rubble_50ae_50f1 + 10;
            FUN_141d_1816();
            puStack_c8e = (undefined1 *)uRam00050b35;
            pcStack_c90 = (char *)uRam00050b33;
            uStack_c92 = 0x4625;
            pcStack_c94 = (char *)s_pile_of_bricks_50ae_5100 + 0xb;
            FUN_4874_000a();
            puStack_c8e = (undefined1 *)&DAT_50ae_3bc4;
            pcStack_c90 = (char *)s_debris_50ae_510f + 3;
            FUN_4874_0059();
            return (int *)0x0;
          case (int *)0x8:
            pbVar1 = (byte *)((int)piVar11 * 3 + 1);
            *pbVar1 = *pbVar1 & 0xfe;
            *(undefined1 *)
             ((int)DAT_5057_013b + (uint)*(byte *)((int)param_2 + 0x2b) * 100 +
             (uint)*(byte *)((int)param_2 + 0x2c) * 2) = *(undefined1 *)((int)param_2 + 0x2e);
            if (((*(byte *)((int)param_2 + 0x30) & 0x10) == 0) &&
               ((*(byte *)((int)param_2 + 0x30) & 0x20) == 0)) {
              puVar5 = (undefined4 *)
                       *(undefined4 *)
                        ((int)uRam000509fa +
                        *(int *)((int)DAT_5057_0108 + (int)(char *)param_1 * 400 + param_1._2_2_ * 8
                                ) * 4);
              while( true ) {
                uStack_a._0_2_ = (uint *)puVar5;
                uStack_a._2_2_ = (int)((ulong)puVar5 >> 0x10);
                uStack_a = (uint *)puVar5;
                if ((uint *)uStack_a == (uint *)0x0 && uStack_a._2_2_ == 0) break;
                if ((DAT_5057_0145 == param_2._2_2_) && (DAT_5057_0143 == (int)param_2)) {
                  FUN_141d_3151();
                }
                FUN_141d_3151();
                puVar5 = *(undefined4 **)uStack_a;
              }
              uVar22 = *(undefined4 *)
                        ((int)uRam00050a02 +
                        *(int *)((int)DAT_5057_0108 + (int)(char *)param_1 * 400 + param_1._2_2_ * 8
                                + 4) * 4);
              uStack_6._0_2_ = (uint)uVar22;
              uStack_6._2_2_ = (int *)((ulong)uVar22 >> 0x10);
              if ((uint)uStack_6 != 0 || uStack_6._2_2_ != (int *)0x0) {
                if ((DAT_5057_0145 == param_2._2_2_) && (DAT_5057_0143 == (int)param_2)) {
                  FUN_141d_3151();
                }
                FUN_141d_3151();
              }
            }
            return (int *)0x0;
          }
          *(undefined2 *)(uVar15 + 4) = piVar11;
          uVar23 = (undefined2)((ulong)piStack_22 >> 0x10);
          iVar9 = *piStack_22;
          uVar24 = (uint)((ulong)uStack_26 >> 0x10);
          piVar11 = (int *)uStack_26;
          piVar11[1] = ((int *)piStack_22)[1];
          *uStack_26 = iVar9;
          if (*uStack_26 != 0 || piVar11[1] != 0) {
            piVar11[8] = piVar11[8] | 1;
            uVar19 = (undefined2)((ulong)*(undefined4 *)uStack_26 >> 0x10);
            iVar9 = (int)*(undefined4 *)uStack_26;
            *(uint *)(iVar9 + 6) = uVar24;
            *(undefined2 *)(iVar9 + 4) = piVar11;
          }
          ((int *)piStack_22)[1] = uVar24;
          *piStack_22 = (int)piVar11;
          piVar11[4] = uVar17;
          uVar23 = (undefined2)((ulong)uStack_2e >> 0x10);
          iVar9 = (int)uStack_2e;
          *(undefined1 *)((int)piVar11 + 0xb) = *(undefined1 *)(iVar9 + 0x14);
          *(undefined1 *)(piVar11 + 6) = *(undefined1 *)(iVar9 + 0x13);
          *(undefined1 *)((int)piVar11 + 0xf) = (undefined1)param_2;
          *(undefined1 *)((int)piVar11 + 0x13) = param_1._0_1_;
          *(undefined1 *)(piVar11 + 9) = param_1._2_1_;
          if ((*(uint *)(iVar9 + 0x1f) & 0x200) != 0) {
            uVar23 = FUN_141d_1753();
            uStack_6 = CONCAT22(uStack_6._2_2_,uVar23);
            FUN_1d01_117a();
          }
          if (param_3 < 0) {
            iVar9 = FUN_1d01_1249();
            if (iVar9 == 0) {
              param_3 = 0;
            }
            else {
              iVar9 = FUN_174e_0573();
              param_3 = (iVar9 + -1) * 2;
            }
          }
          uVar23 = (undefined2)((ulong)uStack_2e >> 0x10);
          uVar19 = (undefined2)((ulong)uStack_26 >> 0x10);
          if (*(char *)((int)uStack_2e + 0x13) == '\0') {
            *(undefined1 *)((int *)uStack_26 + 5) = 10;
          }
          else {
            uVar15 = (uint)*(byte *)((int)uStack_2e + 0x13);
            uVar24 = uVar15 % 10;
            *(char *)((int *)uStack_26 + 5) = (char)((ulong)uVar15 / 10) + '\x02';
          }
          cVar8 = FUN_174e_0573();
          *(char *)((int *)uStack_26 + 5) = (char)((int *)uStack_26)[5] + cVar8;
          uVar23 = (undefined2)((ulong)uStack_2e >> 0x10);
          iVar9 = (int)uStack_2e;
          if (*(int *)(iVar9 + 0x15) != 0 || *(int *)(iVar9 + 0x17) != 0) {
            uVar19 = (undefined2)((ulong)*(undefined4 *)(iVar9 + 0x15) >> 0x10);
            piVar11 = (int *)((int)*(undefined4 *)(iVar9 + 0x15) + param_3 * 2);
            uStack_e = (int *)CONCAT22(uVar19,piVar11);
            _iStack_1e = CONCAT22((char *)s_stiletto_50ae_43ed + 2,*piVar11 * 0x10 + 10);
            cVar8 = FUN_141d_1753();
            *(char *)((int *)uStack_26 + 5) = (char)((int *)uStack_26)[5] + cVar8;
            FUN_1d01_117a();
          }
          if ((*(uint *)((int)uStack_2e + 0x1f) & 0x800) != 0) {
            uVar23 = FUN_141d_1753();
            uStack_6 = CONCAT22(uStack_6._2_2_,uVar23);
            FUN_1d01_117a();
          }
          uVar23 = (undefined2)((ulong)uStack_2e >> 0x10);
          if ((*(uint *)((int)uStack_2e + 0x1f) & 0x400) == 0) {
            ((int *)uStack_26)[8] = ((int *)uStack_26)[8] | 8;
          }
          if ((3 < (int)pcVar7) && ((int)pcVar7 < 7)) goto LAB_1d01_1d18;
          if (((*(uint *)((int)uStack_2e + 0x1f) & 0x200) != 0) &&
             (iVar9 = FUN_174e_0573(), iVar9 < 0xe)) {
            ((int *)uStack_26)[8] = ((int *)uStack_26)[8] | 0x200;
            if (2 < (int)uVar17) {
              uVar24 = (int)uVar17 % 4;
              FUN_174e_0573();
            }
            FUN_1d01_117a();
            iVar9 = FUN_174e_0573();
            if (iVar9 < 0xb) goto LAB_1d01_1d2d;
          }
          if (((*(uint *)((int)uStack_2e + 0x1d) & 0x400) != 0) &&
             (iVar9 = FUN_174e_0573(), iVar9 < 0xe)) {
            ((int *)uStack_26)[8] = ((int *)uStack_26)[8] | 0x100;
            if (2 < (int)uVar17) {
              FUN_174e_0573();
              uVar24 = (int)uVar17 % 3;
            }
            FUN_1d01_117a();
            if (2 < (int)uVar17) {
              uVar24 = (int)uVar17 % 3;
              FUN_174e_0573();
            }
            FUN_1d01_117a();
            iVar9 = FUN_174e_0573();
            if (iVar9 < 0xb) goto LAB_1d01_1d2d;
          }
          if (param_4 < 0) {
            iVar9 = FUN_1d01_12d3();
            if (iVar9 == 0) goto LAB_1d01_1d2d;
            FUN_174e_0573();
            param_4 = FUN_1d01_134d();
          }
          uVar22 = *(undefined4 *)((int)uStack_2e + 0x19);
          uStack_a = (uint *)CONCAT22((int)((ulong)uVar22 >> 0x10),
                                      (uint *)((int)uVar22 + param_4 * 2));
          while (*uStack_a != 0) {
            uVar24 = (uint)((ulong)*uStack_a * 10 >> 0x10);
            uStack_1a = (uint *)CONCAT22((char *)s_stiletto_50ae_43ed + 2,
                                         (uint *)((int)((ulong)*uStack_a * 10) + 0x676));
            while( true ) {
              if ((uint *)uStack_1a == (uint *)0x0 && uStack_1a._2_2_ == 0) break;
              uStack_6 = CONCAT22(uStack_6._2_2_,*uStack_1a) & 0xffff8000;
              if ((uint)uStack_6 != 0) {
                uVar24 = (uint)((ulong)(*uStack_1a & 0x7fff) * 0x21 >> 0x10);
              }
              uVar23 = FUN_31b3_00f9();
              _iStack_16 = CONCAT22(uVar24,uVar23);
              if (((uint *)uStack_1a)[4] == 0) {
                uVar24 = uStack_26._2_2_;
                FUN_1d01_1e0b();
                uStack_1a = (uint *)0x0;
              }
              else {
                FUN_1d01_1e0b();
                lVar6 = (ulong)((uint *)uStack_1a)[4] * 10;
                uVar24 = (uint)((ulong)lVar6 >> 0x10);
                uStack_1a = (uint *)CONCAT22((char *)s_stiletto_50ae_43ed + 2,
                                             (uint *)((int)lVar6 + 0x676));
              }
            }
            uStack_a = (uint *)CONCAT22(uStack_a._2_2_,(uint *)uStack_a + 1);
          }
LAB_1d01_1d18:
          uStack_2e = 0;
LAB_1d01_1d2d:
          uVar23 = (undefined2)((ulong)uStack_26 >> 0x10);
          if ((((int *)uStack_26)[8] & 0x200U) == 0) {
            if ((((int *)uStack_26)[8] & 0x100U) == 0) {
              return (int *)piStack_22;
            }
            uVar17 = FUN_141d_2648();
            uVar24 = uVar24 | uVar17;
            if (uVar24 == 0) {
              return (int *)piStack_22;
            }
            iVar9 = FUN_141d_2648();
            _iStack_16 = CONCAT22(uVar24,iVar9);
            uVar17 = uVar24;
            if (iVar9 != 0 || uVar24 != 0) {
              lVar6 = (ulong)*(uint *)(iVar9 + 0x12) * 0xffff;
              uVar17 = (uint)((ulong)lVar6 >> 0x10);
              *(undefined2 *)(iVar9 + 0x12) = (int)lVar6;
            }
            iStack_16 = FUN_141d_2648();
            uStack_14 = uVar17;
          }
          else {
            uVar17 = FUN_141d_2648();
            uVar24 = uVar24 | uVar17;
            if (uVar24 == 0) {
              return (int *)piStack_22;
            }
            iStack_16 = FUN_141d_2648();
            uStack_14 = uVar24;
          }
          if (iStack_16 != 0 || uStack_14 != 0) {
            *(int *)(iStack_16 + 0x12) = -*(int *)(iStack_16 + 0x12);
          }
          return (int *)piStack_22;
        }
      }
      local_658 = local_658 + 1;
    }
  }
  local_648 = 0;
  for (iVar9 = 0; iVar9 < local_646; iVar9 = iVar9 + 1) {
    for (iVar14 = 0; iVar14 < local_644; iVar14 = iVar14 + 1) {
      if (((&local_c98)[iVar14 + iVar9 * 0x14] == 1) && (local_978[iVar14 + iVar9 * 0x14] == 1)) {
        local_648 = 1;
      }
    }
  }
  if (local_648 == 0) {
    local_658 = 0;
    for (iVar9 = 0; iVar9 < local_646; iVar9 = iVar9 + 1) {
      for (iVar14 = 0; iVar14 < local_644; iVar14 = iVar14 + 1) {
        if ((&local_c98)[iVar14 + iVar9 * 0x14] == 1) goto LAB_174e_2e9d;
        local_658 = local_658 + 1;
      }
    }
  }
LAB_174e_2f56:
  local_658 = 0;
  for (iVar9 = 0; iVar9 < local_646; iVar9 = iVar9 + 1) {
    for (iVar14 = 0; iVar14 < local_644; iVar14 = iVar14 + 1) {
      if (((&local_c98)[iVar14 + iVar9 * 0x14] == 1) && (local_978[iVar14 + iVar9 * 0x14] == 0)) {
        local_64a = -1;
        local_64c = 0;
        for (local_650 = 0; local_650 < local_646; local_650 = local_650 + 1) {
          for (local_64e = 0; local_64e < local_644; local_64e = local_64e + 1) {
            if ((((&local_c98)[local_64e + local_650 * 0x14] == 1) &&
                (local_978[local_64e + local_650 * 0x14] == 1)) &&
               ((local_64a == -1 ||
                (uVar24 = local_322[local_64c] - local_322[local_658] >> 0xf,
                uVar17 = local_642[local_64c] - local_642[local_658] >> 0xf,
                uVar15 = local_322[local_64a] - local_322[local_658] >> 0xf,
                uVar13 = local_642[local_64a] - local_642[local_658] >> 0xf,
                (int)(((local_322[local_64c] - local_322[local_658] ^ uVar24) - uVar24) +
                     ((local_642[local_64c] - local_642[local_658] ^ uVar17) - uVar17)) <
                (int)(((local_322[local_64a] - local_322[local_658] ^ uVar15) - uVar15) +
                     ((local_642[local_64a] - local_642[local_658] ^ uVar13) - uVar13)))))) {
              local_64a = local_64c;
            }
            local_64c = local_64c + 1;
          }
        }
        FUN_174e_0664();
      }
      local_658 = local_658 + 1;
    }
  }
  if (0x14 < DAT_5057_0120) {
    FUN_174e_27bf();
  }
  FUN_174e_220a();
  FUN_174e_2277();
  if ((10 < DAT_5057_0120) && (iVar9 = FUN_174e_0573(), iVar9 < 4)) {
    DAT_509f_0046 = 1;
    FUN_174e_262d();
  }
  return (int *)0x0;
LAB_174e_2e9d:
  do {
    iVar12 = FUN_4eff_001e();
    local_650 = iVar12 % 0x60 + 2;
    iVar12 = FUN_4eff_001e();
    local_64e = iVar12 % 0x2e + 2;
  } while (*(int *)((int)DAT_5057_0108 + local_650 * 400 + local_64e * 8 + 6) != 2);
  FUN_174e_0664();
  local_978[iVar14 + iVar9 * 0x14] = 1;
  goto LAB_174e_2f56;
}

