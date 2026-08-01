/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_2de8_38f5 at 2de8:38f5
 * Census entries: 25F8:38F5
 */


/* WARNING: Control flow encountered bad instruction data */
/* WARNING: Instruction at (ram,0x00030145) overlaps instruction at (ram,0x00030144)
    */
/* WARNING: Unable to track spacebase fully for stack */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far
FUN_2de8_38f5(int *param_1,int *param_2,int param_3,int param_4,char *param_5,int param_6,
             int param_7)

{
  char *pcVar1;
  uint *puVar2;
  byte *pbVar3;
  int *piVar4;
  undefined2 *puVar5;
  int iVar6;
  int iVar7;
  uint *puVar8;
  char *pcVar9;
  char *pcVar10;
  uint uVar11;
  uint uVar12;
  char *pcVar13;
  int *piVar14;
  int *piVar15;
  undefined1 *puVar16;
  undefined2 unaff_SI;
  undefined2 *unaff_DI;
  int iVar17;
  char *pcVar18;
  undefined2 uVar19;
  undefined2 unaff_SS;
  bool bVar20;
  char *pcStack_16;
  char *local_10;
  char *local_e;
  char *local_8;
  uint local_6;
  uint local_4;
  
  puVar16 = &stack0xfffe;
  pcStack_16 = (char *)0x4fe3;
  pcVar9 = (char *)(param_3 - *param_1);
  pcVar10 = (char *)(param_4 - *param_2);
  uVar11 = (int)pcVar9 >> 0xf;
  iVar6 = ((uint)pcVar9 ^ uVar11) - uVar11;
  uVar12 = (int)pcVar10 >> 0xf;
  iVar7 = ((uint)pcVar10 ^ uVar12) - uVar12;
  iVar17 = (int)((ulong)param_2 >> 0x10);
  local_8 = (char *)(*param_2 * (int)pcVar9 - *param_1 * (int)pcVar10);
  if (iVar6 == iVar7) {
    local_6 = 1;
  }
  if (iVar6 < iVar7) {
    local_6 = 8;
  }
  if (iVar7 < iVar6) {
    local_6 = 0x10;
  }
  if (((uint)pcVar9 ^ uVar11) == uVar11) {
    local_6 = 2;
  }
  pcVar13 = local_8;
  local_10 = pcVar9;
  local_e = pcVar10;
  if (((uint)pcVar10 ^ uVar12) == uVar12) {
    local_6 = 4;
  }
  while ((local_10 != (char *)0x0 || (local_e != (char *)0x0))) {
    puVar8 = (uint *)(local_6 + -1);
    if (puVar8 < (char *)s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004 + 0xc) {
      piVar14 = (int *)((int)puVar8 * 2);
      piVar15 = (int *)param_1;
      pcVar18 = (char *)((ulong)param_1 >> 0x10);
      switch(puVar8) {
      case (uint *)0x0:
        FUN_31b3_01cb();
        if (*(int *)((int)pcVar9 * 0x21 + 0x15) != 0) {
          uVar19 = (undefined2)(ZEXT24(pcVar9) * 0x21 >> 0x10);
          iVar6 = FUN_31b3_00f9();
          *(uint *)(iVar6 + 0xc) = *(uint *)(iVar6 + 0xc) | 1;
          FUN_31b3_01cb();
          *(uint *)(local_10 + 0xc) = *(uint *)(local_10 + 0xc) | 2;
        }
        FUN_1af5_019e();
        pbVar3 = (byte *)((int)DAT_5057_013b + (int)pcVar10 * 100 + iVar17 * 2 + 1);
        *pbVar3 = *pbVar3 | 1;
        FUN_141d_26de();
        return 0;
      case (uint *)0x1:
        *piVar14 = (int)puVar8;
        if (*piVar14 != 0 || piVar14[1] != 0) {
          uVar19 = (undefined2)((ulong)*(undefined4 *)piVar14 >> 0x10);
          iVar6 = (int)*(undefined4 *)piVar14;
          *(int *)(iVar6 + 6) = iVar17;
          *(undefined2 *)(iVar6 + 4) = piVar14;
        }
        piVar15[1] = iVar17;
        *param_1 = (int)(int *)param_2;
        return 0;
      case (uint *)0x2:
        *(char **)((char *)((int)piVar14 + (int)pcVar9) + -0x46) =
             (char *)(*(int *)((char *)((int)piVar14 + (int)pcVar9) + -0x46) + (int)puVar8);
        uVar11 = *puVar8;
        iVar6 = *(int *)(local_6 + 1);
        iVar7 = *(int *)(local_6 + 3);
        *(int *)(local_6 + 0xd) = *(int *)(local_6 + 0xd) * *(int *)0x9a3;
        *(int *)(local_6 + 0xb) = ((iVar6 - DAT_5057_0114) + 1) * DAT_6194_098b;
        *(undefined2 *)(local_6 + 9) = 0x3000;
        *(undefined2 *)(local_6 + 7) = 0x8340;
        FUN_1000_11c6();
        *(undefined2 *)(local_6 + 0xd) = 0;
        *(undefined2 *)(local_6 + 0xb) = DAT_5057_0112;
        *(undefined2 *)(local_6 + 9) = DAT_5057_0110;
        *(int *)(local_6 + 7) = ((uVar11 - DAT_5057_0116) + 1) * DAT_6194_09a3;
        *(int *)(local_6 + 5) = ((iVar6 - DAT_5057_0114) + 1) * DAT_6194_098b;
        *(undefined2 *)(local_6 + 3) = 0x1000;
        *(undefined2 *)(local_6 + 1) = 0x8389;
        FUN_1000_16bc();
        DAT_5057_0060 = ((char *)s_you_must_have_two_potions__5f81_0601 + 0x15)[iVar7];
        *(undefined2 *)(local_6 + 0xd) = (char *)s_broad_sword_50ae_43a2 + 5;
        *(undefined2 *)(local_6 + 0xb) = 0x60;
        *(undefined2 *)(local_6 + 9) = 0;
        *(undefined2 *)(local_6 + 7) = 0x1000;
        *(undefined2 *)(local_6 + 5) = 0x83a8;
        FUN_4625_0d4c();
        *(undefined2 *)(local_6 + 0xd) =
             *(undefined2 *)((char *)s_you_must_have_two_potions__5f81_0601 + 0x13 + iVar7);
        *(undefined2 *)(local_6 + 0xb) =
             *(undefined2 *)((char *)s_you_must_have_two_potions__5f81_0601 + 0x11 + iVar7);
        *(undefined2 *)(local_6 + 9) = 0x4625;
        *(undefined2 *)(local_6 + 7) = 0x83b6;
        FUN_44f9_0cc2();
        *(undefined2 *)(local_6 + 0xd) = DAT_5057_0145;
        *(undefined2 *)(local_6 + 0xb) = DAT_5057_0143;
        *(undefined2 *)(local_6 + 9) = 0x44f9;
        *(undefined2 *)(local_6 + 7) = 0x83cc;
        iVar6 = FUN_141d_19e1();
        if (iVar6 == 0) {
          *(uint *)(local_6 + 0xd) = (uint)*(byte *)((int *)_DAT_5057_0143 + 0x17);
          *(undefined2 *)(local_6 + 0xb) = 4;
          *(undefined2 *)(local_6 + 9) = 0;
          *(uint *)(local_6 + 7) = (uint)*(byte *)((int *)_DAT_5057_0143 + 0x16);
          *(uint *)(local_6 + 5) = (uint)*(byte *)((int)(int *)_DAT_5057_0143 + 0x2b);
          *(undefined2 *)(local_6 + 3) = 0x141d;
          *(undefined2 *)(local_6 + 1) = 0x8411;
          FUN_141d_153a();
        }
        *(undefined2 *)(local_6 + 0xd) = DAT_5057_0145;
        *(undefined2 *)(local_6 + 0xb) = DAT_5057_0143;
        *(undefined2 *)(local_6 + 9) = 0x141d;
        *(undefined2 *)(local_6 + 7) = 0x8428;
        FUN_2de8_2d71();
        *(undefined2 *)(local_6 + 0xd) = *(undefined2 *)(iVar7 + 8);
        *(undefined2 *)(local_6 + 0xb) = *(undefined2 *)(iVar7 + 6);
        *(undefined2 *)(local_6 + 9) = 0x2de8;
        *(undefined2 *)(local_6 + 7) = 0x8435;
        iVar6 = FUN_3bd6_2237();
        piVar4 = (int *)((int)*(undefined4 *)(iVar7 + 6) + 0x24);
        *piVar4 = *piVar4 + iVar6;
        return 1;
      case (uint *)0x3:
        FUN_2de8_316f();
        return 1;
      case (uint *)0x4:
        FUN_4625_1249();
        if (((char *)DAT_5057_0135._2_2_ == DAT_5057_0145) &&
           ((int *)DAT_5057_0135 == DAT_5057_0143)) {
                    /* WARNING: Subroutine does not return */
          FUN_174e_030b();
        }
        return 0;
      case (uint *)0x5:
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b();
      case (uint *)0x6:
        iVar6 = FUN_31b3_00f9();
        *(undefined2 *)(iVar6 + 0xc) = 1;
        pcStack_16 = local_8;
        FUN_31b3_01cb();
        pcStack_16 = (char *)0x7;
        FUN_31b3_00f9();
        pcStack_16 = pcVar13;
        FUN_31b3_01cb();
        pcStack_16 = (char *)0x70;
        FUN_31b3_0229();
        if ((DAT_5057_0145 == pcVar18) && (DAT_5057_0143 == piVar15)) {
                    /* WARNING: Subroutine does not return */
          pcStack_16 = (char *)0x3000;
          FUN_174e_030b();
        }
        pcStack_16 = (char *)s_sprig_of_poison_ivy_50ae_4fe8 + 0xd;
        FUN_2bbc_1498();
        pcStack_16 = (char *)0x2bbc;
        FUN_1f48_005f();
        pcStack_16 = (char *)s_sprig_of_poison_ivy_50ae_4fe8 + 0xd;
        FUN_2bbc_14ca();
        pcStack_16 = (char *)s_sprig_of_poison_ivy_50ae_4fe8 + 0xd;
        FUN_2bbc_14ca();
                    /* WARNING: Subroutine does not return */
        pcStack_16 = (char *)0x2bbc;
        FUN_174e_030b();
      case (uint *)0x7:
        iVar6 = FUN_2de8_38f5();
        if (iVar6 == 0) {
          return 0;
        }
        DAT_5ca5_19e1 = *(undefined2 *)CONCAT22(unaff_SI,unaff_DI);
        DAT_5ca5_19e3 = *(undefined2 *)CONCAT22(local_e,local_10);
        break;
      case (uint *)0x8:
        pcVar10 = (char *)*puVar8;
        pcVar9 = (char *)*(undefined2 *)(local_6 + 1);
        puVar16 = (undefined1 *)*(undefined2 *)(local_6 + 3);
      case (uint *)0xa:
        FUN_4625_0d4c();
        *(undefined1 *)((int)DAT_5057_013b + (int)pcVar9 * 100 + (int)pcVar10 * 2) = DAT_5057_0060;
        pbVar3 = (byte *)((int)DAT_5057_013b + (int)pcVar9 * 100 + (int)pcVar10 * 2 + 1);
        *pbVar3 = *pbVar3 | 1;
        if (*(int *)((*(uint *)((int)*(undefined4 *)(puVar16 + 10) + 8) & 0x7fff) * 0x21 + 0x11) !=
            0) {
          uVar19 = (undefined2)((ulong)DAT_50ac_000e >> 0x10);
          piVar14 = (int *)((int)DAT_50ac_000e +
                           *(int *)((int)DAT_5057_0108 + (int)pcVar9 * 400 + (int)pcVar10 * 8 + 2) *
                           4);
          iVar6 = piVar14[1];
          iVar7 = *piVar14;
          *(int *)(puVar16 + -8) = iVar6;
          *(int *)(puVar16 + -10) = iVar7;
          if (iVar6 != 0 || iVar7 != 0) {
            pcStack_16 = *(char **)(puVar16 + 0xc);
            puVar5 = (undefined2 *)
                     (*(int *)((*(uint *)((int)*(undefined4 *)(puVar16 + 10) + 8) & 0x7fff) * 0x21 +
                              0x11) * 4 + 0x16d1);
            uVar19 = (*(code *)*puVar5)();
            *(undefined2 *)(puVar16 + -2) = uVar19;
          }
        }
        if (*(int *)((*(uint *)((int)*(undefined4 *)(puVar16 + 10) + 8) & 0x7fff) * 0x21 + 0xf) != 0
           ) {
          uVar19 = (undefined2)((ulong)DAT_50ac_000a >> 0x10);
          piVar14 = (int *)((int)DAT_50ac_000a +
                           *(int *)((int)DAT_5057_0108 + (int)pcVar9 * 400 + (int)pcVar10 * 8) * 4);
          iVar6 = piVar14[1];
          iVar7 = *piVar14;
          *(int *)(puVar16 + -4) = iVar6;
          *(int *)(puVar16 + -6) = iVar7;
          if (iVar6 != 0 || iVar7 != 0) {
            pcStack_16 = *(char **)(puVar16 + 0xc);
            puVar5 = (undefined2 *)
                     (*(int *)((*(uint *)((int)*(undefined4 *)(puVar16 + 10) + 8) & 0x7fff) * 0x21 +
                              0xf) * 4 + 0x16d1);
            uVar19 = (*(code *)*puVar5)();
            *(undefined2 *)(puVar16 + -2) = uVar19;
          }
        }
        uVar19 = (undefined2)((ulong)*(undefined4 *)(puVar16 + 10) >> 0x10);
        if (*(int *)((*(uint *)((int)*(undefined4 *)(puVar16 + 10) + 8) & 0x7fff) * 0x21 + 0x13) !=
            0) {
          puVar5 = (undefined2 *)
                   (*(int *)((*(uint *)(*(int *)(puVar16 + 10) + 8) & 0x7fff) * 0x21 + 0x13) * 4 +
                   0x16d1);
          pcStack_16 = pcVar10;
          uVar19 = (*(code *)*puVar5)();
          *(undefined2 *)(puVar16 + -2) = uVar19;
        }
        pbVar3 = (byte *)((int)DAT_5057_013b + (int)pcVar9 * 100 + (int)pcVar10 * 2 + 1);
        *pbVar3 = *pbVar3 & 0xfd;
        return *(undefined2 *)(puVar16 + -2);
      case (uint *)0x9:
        FUN_2bbc_14ca();
        pcStack_16 = (char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14;
        FUN_2bbc_14ca();
                    /* WARNING: Subroutine does not return */
        pcStack_16 = (char *)0x2bbc;
        FUN_174e_030b();
      case (uint *)0xb:
        in(pcVar13);
        pcVar9 = (char *)((int *)param_2)[9];
        do {
          iVar6 = FUN_141d_2648();
          do {
            if ((iVar6 == 0 && pcVar13 == (char *)0x0) || ((int)pcVar9 < 1)) {
              if (((char *)DAT_5057_0135._2_2_ == DAT_5057_0145) &&
                 ((int *)DAT_5057_0135 == DAT_5057_0143)) {
                if (iVar6 == 0 && pcVar13 == (char *)0x0) {
                    /* WARNING: Subroutine does not return */
                  FUN_174e_030b();
                }
                    /* WARNING: Subroutine does not return */
                FUN_174e_030b();
              }
              return 0;
            }
            pcVar9 = pcVar9 + -*(int *)(iVar6 + 0x12);
          } while ((int)pcVar9 < 0);
          pcVar13 = pcVar9;
          FUN_141d_2ce5();
        } while( true );
      case (uint *)0xc:
        pcVar1 = &stack0xfffe + (int)pcVar10;
        *pcVar1 = *pcVar1 + '\x01';
        if (((((*pcVar1 == '\0') || (pcVar9 == (char *)0xd)) || (pcVar9 == (char *)0xf)) ||
            (pcVar9 == (char *)0x6)) && (iVar6 = FUN_174e_0573(), iVar6 < 6)) {
                    /* WARNING: Subroutine does not return */
          FUN_174e_030b();
        }
        if (((((pcVar9 == (char *)&DAT_4fe3_0002) ||
              (pcVar9 == (char *)s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004 + 3)) ||
             ((pcVar9 == (char *)s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004 + 4 ||
              ((pcVar9 == (char *)s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004 + 5 ||
               (pcVar9 == (char *)((int)(undefined2 *)&DAT_4fe3_0002 + 1))))))) ||
            (pcVar9 == (char *)s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004 + 0x11)) &&
           (iVar6 = FUN_174e_0573(), iVar6 < 6)) {
                    /* WARNING: Subroutine does not return */
          FUN_174e_030b();
        }
        if (((((pcVar9 == (char *)s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004 + 8) ||
              (pcVar9 == (char *)s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004 + 10)) ||
             (pcVar9 == (char *)s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004 + 0xb)) ||
            ((pcVar9 == (char *)s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004 + 2 ||
             (pcVar9 == (char *)s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004 + 0x10)))) &&
           (iVar6 = FUN_174e_0573(), iVar6 < 6)) {
                    /* WARNING: Subroutine does not return */
          FUN_174e_030b();
        }
        if ((((pcVar9 == (char *)s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004 + 2) ||
             (pcVar9 == (char *)s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004 + 7)) ||
            ((pcVar9 == (char *)s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004 + 1 ||
             (pcVar9 == (char *)s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004 + 9)))) &&
           (iVar6 = FUN_174e_0573(), iVar6 < 6)) {
                    /* WARNING: Subroutine does not return */
          FUN_174e_030b();
        }
        iVar6 = FUN_174e_0573();
        piVar4 = (int *)((int)*(undefined4 *)(piVar15 + 10) + 0xe);
        *piVar4 = *piVar4 - iVar6 / 3;
        if ((((pcVar9 == (char *)0x1) ||
             (pcVar9 == (char *)s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004 + 0x11)) ||
            (pcVar9 == (char *)s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004)) ||
           (((pcVar9 == (char *)s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004 + 1 ||
             (pcVar9 == (char *)((int)(undefined2 *)&DAT_4fe3_0002 + 1))) ||
            ((pcVar9 == (char *)s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004 + 9 ||
             ((pcVar9 == (char *)s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004 + 0xb ||
              (pcVar9 == (char *)s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004 + 2)))))))) {
          iVar6 = 6;
        }
        else {
          iVar6 = 3;
        }
        iVar7 = FUN_174e_0573();
        if (iVar6 <= iVar7) {
          FUN_4874_028c();
          FUN_4874_000a();
          do {
            while( true ) {
              if (local_8 != (char *)0x0) {
                if ((DAT_5057_0145 == pcVar18) && (DAT_5057_0143 == piVar15)) {
                  FUN_4874_01e4();
                }
                return 1;
              }
              if ((char)piVar15[0x14] == '\x01') {
                local_4 = 0;
                local_6 = 0;
              }
              else {
                local_4 = *(uint *)((int)pcVar9 * 4 + 0x353c);
                local_6 = *(uint *)((int)pcVar9 * 4 + 0x353a);
                for (iVar6 = 0; iVar6 < (int)(*(byte *)(piVar15 + 0x14) - 2); iVar6 = iVar6 + 1) {
                  if ((local_4 < 5) && (local_4 < 4)) {
                    bVar20 = CARRY2(local_6,local_6);
                    local_6 = local_6 * 2;
                    local_4 = local_4 * 2 + (uint)bVar20;
                  }
                  else {
                    local_4 = local_4 + 4;
                  }
                }
              }
              uVar19 = (undefined2)((ulong)*(undefined4 *)(piVar15 + 10) >> 0x10);
              iVar6 = (int)*(undefined4 *)(piVar15 + 10);
              uVar11 = *(uint *)(iVar6 + 0x16);
              if ((uVar11 <= local_4) && ((uVar11 < local_4 || (*(uint *)(iVar6 + 0x14) < local_6)))
                 ) break;
              local_8 = (char *)0x1;
            }
            *(char *)(piVar15 + 0x14) = (char)piVar15[0x14] + -1;
          } while ((DAT_5057_0145 != pcVar18) || (DAT_5057_0143 != piVar15));
                    /* WARNING: Subroutine does not return */
          FUN_174e_030b();
        }
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b();
      case (uint *)0xd:
        s_g___give_item_or_coins_5ff0_0247._8_2_ =
             (int)&pcStack_16 + s_g___give_item_or_coins_5ff0_0247._8_2_;
        puVar2 = (uint *)(&stack0x1126 + (int)pcVar9);
        uVar11 = *puVar2;
        *puVar2 = *puVar2 + (int)piVar14 + 1U;
        if (local_6 + 0x7ceb != (uint)CARRY2(uVar11,(int)piVar14 + 1U)) {
          FUN_4f4a_0043();
                    /* WARNING: Subroutine does not return */
          FUN_174e_030b();
        }
        FUN_2de8_35de();
        FUN_141d_26de();
        return 0;
      case (uint *)0xe:
                    /* WARNING: Bad instruction - Truncating control flow here */
        halt_baddata();
      case (uint *)0xf:
        iVar6 = FUN_31b3_00f9();
        *(uint *)(iVar6 + 0xc) = *(uint *)(iVar6 + 0xc) | 1;
        pcStack_16 = (char *)0x0;
        iVar6 = FUN_31b3_00f9();
        FUN_31b3_01cb();
        *(uint *)(iVar6 + 0xc) = *(uint *)(iVar6 + 0xc) | 1;
        pcStack_16 = (char *)0x0;
        pcStack_16 = (char *)FUN_31b3_00f9();
        FUN_31b3_01cb();
        pcStack_16 = pcVar9;
        FUN_1af5_019e();
        uVar19 = (undefined2)((ulong)DAT_50ac_000e >> 0x10);
        piVar14 = (int *)((int)DAT_50ac_000e +
                         *(int *)((int)DAT_5057_0108 + (int)pcVar9 * 400 + (int)pcVar10 * 8 + 2) * 4
                         );
        pcStack_16 = (char *)*piVar14;
        if (piVar14[1] != 0 || pcStack_16 != (char *)0x0) {
          FUN_3844_25e7();
        }
        return 0;
      }
      goto LAB_2de8_38b7;
    }
    iVar6 = FUN_141d_1a33();
    if (((iVar6 != 0) && (iVar6 = FUN_141d_1128(), iVar6 != 0)) && (param_6 != 0)) {
      FUN_1000_11c6();
      DAT_5057_0060 = (undefined1)param_6;
      *(undefined1 *)((int)DAT_5057_013b + *param_1 * 100 + *param_2 * 2) = (undefined1)param_6;
      FUN_4625_0d4c();
      pbVar3 = (byte *)((int)DAT_5057_013b + *param_1 * 100 + *param_2 * 2 + 1);
      *pbVar3 = *pbVar3 | 1;
    }
    if ((param_7 == 0) &&
       ((iVar6 = *(int *)((int)DAT_5057_0108 + *param_1 * 400 + *param_2 * 8 + 6), iVar6 == 3 ||
        (iVar6 == 8)))) {
      return 0;
    }
    if ((char *)s_you_must_have_two_potions__5f81_0601 + 0x15 + (int)param_5 == (char *)0x0 ||
        (int)param_5 < 10) break;
    pcVar13 = (char *)(param_4 - *param_2);
    param_5 = (char *)s_you_must_have_two_potions__5f81_0601 + 0x15 + (int)param_5;
    local_10 = (char *)(param_3 - *param_1);
    local_e = (char *)(param_4 - *param_2);
  }
  if (((char *)DAT_5057_0135._2_2_ == DAT_5057_0145) && ((int *)DAT_5057_0135 == DAT_5057_0143)) {
    FUN_2de8_2d71();
  }
  return 1;
LAB_2de8_38b7:
  if ((int *)param_2 == (int *)0x0 && param_2._2_2_ == 0) {
LAB_2de8_38bf:
    if ((DAT_5057_0145 != pcVar18) || (DAT_5057_0143 != piVar15)) {
      pcStack_16 = pcVar18;
      iVar6 = FUN_3bd6_2237();
      piVar15[0x12] = piVar15[0x12] + iVar6;
    }
    return 1;
  }
  pcStack_16 = (char *)((int *)param_2)[9];
  FUN_2de8_2e6e();
  if ((((int *)param_2)[6] & 2U) == 0) goto LAB_2de8_38bf;
  param_2 = *(int **)param_2;
  goto LAB_2de8_38b7;
}

