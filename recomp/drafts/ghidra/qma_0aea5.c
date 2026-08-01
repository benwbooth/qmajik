/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_174e_39c5 at 174e:39c5
 * Census entries: 0F5E:39C5
 */


/* WARNING: Control flow encountered bad instruction data */
/* WARNING: Instruction at (ram,0x0001a4b8) overlaps instruction at (ram,0x0001a4b7)
    */
/* WARNING: Unable to track spacebase fully for stack */
/* WARNING: Removing unreachable block (ram,0x0001e896) */
/* WARNING: Removing unreachable block (ram,0x0001e8a9) */
/* WARNING: Removing unreachable block (ram,0x000173d8) */
/* WARNING: Removing unreachable block (ram,0x000173e1) */
/* WARNING: Removing unreachable block (ram,0x000173ec) */
/* WARNING: Removing unreachable block (ram,0x0001733b) */
/* WARNING: Removing unreachable block (ram,0x0001735b) */
/* WARNING: Removing unreachable block (ram,0x00017363) */
/* WARNING: Removing unreachable block (ram,0x0001736e) */
/* WARNING: Removing unreachable block (ram,0x00017376) */
/* WARNING: Removing unreachable block (ram,0x00017382) */
/* WARNING: Removing unreachable block (ram,0x0001738e) */
/* WARNING: Removing unreachable block (ram,0x00017395) */
/* WARNING: Removing unreachable block (ram,0x000173b8) */
/* WARNING: Removing unreachable block (ram,0x000173ee) */
/* WARNING: Removing unreachable block (ram,0x000173ef) */
/* WARNING: Removing unreachable block (ram,0x000173bd) */
/* WARNING: Removing unreachable block (ram,0x000173c5) */
/* WARNING: Removing unreachable block (ram,0x000173d0) */
/* WARNING: Removing unreachable block (ram,0x0001734f) */
/* WARNING: Removing unreachable block (ram,0x0000fff5) */
/* WARNING: Type propagation algorithm not settling */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int * __cdecl16far FUN_174e_39c5(undefined4 *param_1,int *param_2,undefined1 *param_3,int param_4)

{
  byte *pbVar1;
  char *pcVar2;
  byte *pbVar3;
  int *piVar4;
  undefined1 *puVar5;
  undefined4 *puVar6;
  code *pcVar7;
  long lVar8;
  char cVar9;
  undefined2 uVar10;
  int *piVar11;
  int iVar12;
  int *piVar13;
  int *piVar14;
  undefined2 extraout_DX;
  undefined2 extraout_DX_00;
  uint *puVar15;
  uint uVar16;
  uint uVar17;
  uint uVar18;
  int in_DX;
  int iVar19;
  char cVar23;
  uint uVar20;
  undefined4 *puVar21;
  undefined2 *puVar22;
  int *piVar24;
  int *unaff_BP;
  undefined1 *puVar25;
  int unaff_SI;
  int *piVar26;
  char *pcVar27;
  int iVar28;
  int *unaff_DI;
  undefined2 unaff_ES;
  uint *puVar29;
  uint *puVar30;
  undefined2 uVar31;
  uint *unaff_SS;
  undefined4 uVar32;
  int in_stack_00000000;
  int aiStack_c98 [400];
  int local_978 [400];
  int iStack_658;
  int iStack_656;
  int iStack_654;
  int iStack_652;
  int iStack_650;
  int iStack_64e;
  int iStack_64c;
  int iStack_64a;
  int iStack_648;
  int iStack_646;
  int iStack_644;
  int aiStack_642 [400];
  int aiStack_322 [378];
  undefined4 uStack_2e;
  undefined4 uStack_26;
  int *piStack_22;
  undefined4 uStack_1e;
  undefined4 uStack_1a;
  undefined4 uStack_16;
  uint *puStack_12;
  uint *puStack_10;
  uint *puStack_e;
  uint *puStack_c;
  int *piVar33;
  uint *puVar34;
  
  piVar24 = (int *)&stack0xfffe;
  puVar34 = (uint *)CONCAT22(unaff_SI,(uint *)0x4fe3);
  pcVar27 = (char *)s_stiletto_50ae_43ed + 2;
  piVar26 = (int *)((char *)s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004 + 1);
  piVar33 = (int *)0x174e;
  puStack_c = (uint *)0xaeb7;
  piVar13 = (int *)FUN_174e_0573();
  piVar14 = (int *)((int)piVar13 + -1);
  if ((int *)s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004 < piVar14) {
    return (int *)0x0;
  }
  puVar21 = (undefined4 *)((int)piVar14 * 2);
  puVar30 = (uint *)0x1000;
  switch(piVar14) {
  case (int *)0x0:
    while( true ) {
      cVar9 = *(char *)((int)uRam00050b2b + (uint)*(byte *)((int)puVar21 + 0x2b) * 100 +
                       (uint)*(byte *)((undefined4 *)param_1 + 0xb) * 2);
      s_You_run_into_the_wall__509f_004c[0x14] = cVar9;
      if (cVar9 != ' ') {
        puStack_c = (uint *)0x0;
        puStack_e = (uint *)0x1000;
        puStack_10 = (uint *)0x603f;
        FUN_4625_0d4c();
      }
      for (iVar19 = 0; iVar19 < DAT_6194_0012; iVar19 = iVar19 + 1) {
      }
      puStack_c = (uint *)0x6063;
      iVar19 = FUN_4fde_000f();
      if (iVar19 != 0) break;
      puStack_c = (uint *)0x4fde;
      puStack_e = (uint *)0x5f6b;
      FUN_1000_11c6();
      puStack_c = (uint *)uRam00050b00;
      uVar10 = (undefined2)((ulong)param_1 >> 0x10);
      puStack_e = (uint *)((((uint)*(byte *)((undefined4 *)param_1 + 0xb) - iRam00050b06) + 1) *
                          DAT_6194_09a3);
      puStack_10 = (uint *)((((uint)*(byte *)((int)(undefined4 *)param_1 + 0x2b) - iRam00050b04) + 1
                            ) * DAT_6194_098b);
      puStack_12 = (uint *)0x1000;
      uStack_16 = (uint *)CONCAT22(0x5faf,(uint *)uStack_16);
      FUN_1000_16bc();
      for (iVar19 = 0; iVar19 < DAT_6194_0010; iVar19 = iVar19 + 1) {
      }
      puStack_c = (uint *)0x1000;
      puStack_e = (uint *)0x6001;
      FUN_1000_11c6();
      unaff_ES = (undefined2)((ulong)param_1 >> 0x10);
      puVar21 = (undefined4 *)param_1;
    }
    iVar19 = FUN_141d_3114();
    iVar28 = 0x36;
    piVar13 = (int *)0x1eb9;
    do {
      if (iVar19 == *piVar13) {
                    /* WARNING: Could not recover jumptable at 0x00016085. Too many branches */
                    /* WARNING: Treating indirect jump as call */
        piVar13 = (int *)(*(code *)piVar13[0x36])();
        return piVar13;
      }
      piVar13 = piVar13 + 1;
      iVar28 = iVar28 + -1;
    } while (iVar28 != 0);
                    /* WARNING: Subroutine does not return */
    puStack_c = (uint *)0x1000;
    puStack_e = (uint *)0x6665;
    FUN_174e_030b();
  case (int *)0x1:
    piVar13 = (int *)((int)piVar13 + (uint)((int)piVar14 < 0) + piVar13[-0x3a80]);
    uVar10 = (undefined2)((ulong)param_1 >> 0x10);
    uVar32 = *(undefined4 *)
              ((int)*(undefined4 *)((int)puVar21 + 0x4187) +
               (uint)*(byte *)((int)(undefined4 *)param_1 + 0x12) * 0xb + 5);
    piVar33 = piVar13;
    if ((*(uint *)((int)uVar32 + (uint)*(byte *)((int)(undefined4 *)param_1 + 0xf) * 0x21 + 0x1f) &
        0x8000) != 0) {
      piVar33 = (int *)0x1;
    }
    while( true ) {
      if ((undefined4 *)param_1 == (undefined4 *)0x0 && param_1._2_2_ == 0) {
        return piVar13;
      }
      puStack_c = (uint *)(undefined4 *)param_1;
      puStack_e = (uint *)(int *)param_2;
      puStack_10 = (uint *)*(undefined2 *)((int)(undefined4 *)param_1 + 0x16);
      puStack_12 = *(uint **)((undefined4 *)param_1 + 5);
      uStack_16 = (uint *)0x10007488;
      piVar13 = (int *)FUN_141d_3151();
      uVar10 = (undefined2)((ulong)param_1 >> 0x10);
      if (*(int *)((undefined4 *)param_1 + 4) == 0x80) {
        return piVar13;
      }
      if (piVar33 != (int *)0x0) {
        return piVar13;
      }
      if ((*(uint *)((undefined4 *)param_1 + 4) & 1) == 0) break;
      param_1 = (undefined4 *)*param_1;
    }
    return piVar13;
  case (int *)0x2:
    *(undefined2 *)
     ((int)local_978 +
     CONCAT11((char)((uint)piVar14 >> 8),
              *(undefined1 *)ZEXT24((undefined1 *)((int)puVar21 + ((uint)piVar14 & 0xff)))) +
     in_DX * 2) = 0x4fe3;
LAB_174e_2def:
    iStack_658 = iStack_658 + 1;
    unaff_DI = (int *)((int)unaff_DI + 1);
    while( true ) {
      if ((int)unaff_DI < iStack_644) goto LAB_174e_2ab9;
      piVar13 = (int *)((int)piVar13 + 1);
      if (iStack_646 <= (int)piVar13) break;
      unaff_DI = (int *)0x0;
    }
    iStack_648 = 0;
    for (iVar19 = 0; iVar19 < iStack_646; iVar19 = iVar19 + 1) {
      for (iVar28 = 0; iVar28 < iStack_644; iVar28 = iVar28 + 1) {
        if ((aiStack_c98[iVar28 + iVar19 * 0x14] == 1) && (local_978[iVar28 + iVar19 * 0x14] == 1))
        {
          iStack_648 = 1;
        }
      }
    }
    if (iStack_648 == 0) {
      iStack_658 = 0;
      for (iVar19 = 0; iVar19 < iStack_646; iVar19 = iVar19 + 1) {
        for (iVar28 = 0; iVar28 < iStack_644; iVar28 = iVar28 + 1) {
          if (aiStack_c98[iVar28 + iVar19 * 0x14] == 1) goto LAB_174e_2e9d;
          iStack_658 = iStack_658 + 1;
        }
      }
    }
    goto LAB_174e_2f56;
  case (int *)0x3:
    pcVar2 = (char *)(CONCAT11((char)(((uint)piVar14 & 0x7fff) >> 7),0x1f) + (int)piVar13);
    *pcVar2 = *pcVar2 + (char)in_DX;
    return piVar14;
  case (int *)0x4:
    in(in_DX);
    if (uStack_1e._2_2_ < 1) {
      uVar10 = 0xffff;
    }
    else {
      uVar10 = 1;
    }
    uStack_16 = (uint *)CONCAT22(uVar10,(uint *)uStack_16);
    piVar14 = (int *)-(uStack_1e._2_2_ * (int)piVar13);
    puVar15 = (uint *)((int)piVar14 + (int)(uint *)uStack_1e * (int)unaff_DI);
    puStack_12 = puVar15;
    if ((uint *)uStack_1a == uStack_1a._2_2_) {
      puStack_10 = (uint *)0x1;
    }
    if ((int)(uint *)uStack_1a < (int)uStack_1a._2_2_) {
      puStack_10 = (uint *)((char *)s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004 + 4);
    }
    if ((int)uStack_1a._2_2_ < (int)(uint *)uStack_1a) {
      puStack_10 = (uint *)((char *)s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004 + 0xc);
    }
    if ((uint *)uStack_1a == (uint *)0x0) {
      puStack_10 = (uint *)&DAT_4fe3_0002;
    }
    if (uStack_1a._2_2_ == (uint *)0x0) {
      puStack_10 = (uint *)s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004;
    }
    uStack_1a = uStack_1e;
    while( true ) {
      if (((uint *)uStack_1e == (uint *)0x0) && (uStack_1e._2_2_ == 0)) {
        if (((piVar13 == (int *)param_2) && (unaff_DI == param_2._2_2_)) &&
           (uVar32 = *(undefined4 *)
                      ((int)DAT_50ac_000e +
                      *(int *)((int)uRam00050af8 + (int)piVar13 * 400 + (int)unaff_DI * 8 + 2) * 4),
           (int)uVar32 != 0 || (int)((ulong)uVar32 >> 0x10) != 0)) {
          puStack_e = (uint *)((char *)s_pair_of_gloves_of_throwing_50ae_4614 + 6);
          puStack_c = puVar30;
          iVar19 = FUN_31b3_1c30();
          if ((int)puStack_c <= iVar19) {
            if ((*(byte *)((int)piVar13 + 0x2d) & 0x20) == 0) {
              return piVar13;
            }
            if ((*(byte *)0x5010 & 0x40) != 0) {
              return piVar13;
            }
          }
        }
        return (int *)0x0;
      }
      piVar11 = (int *)((int)puStack_10 + -1);
      if (piVar11 < (char *)s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004 + 0xc) break;
      puVar29 = puVar30;
      if (puStack_e == (uint *)0x0) {
        puVar29 = (uint *)0x1af5;
        puStack_e = (uint *)((char *)s_pair_of_boots_of_jumping_50ae_458d + 9);
        puStack_c = puVar30;
        iVar19 = FUN_1af5_1cb6();
        piVar26 = unaff_DI;
        piVar33 = piVar13;
        piVar14 = unaff_DI;
        if (iVar19 == 0) {
          if (piVar13 != (int *)param_2) {
            return (int *)0x0;
          }
          if (unaff_DI != param_2._2_2_) {
            return (int *)0x0;
          }
        }
      }
      uStack_1e = (uint *)CONCAT22((int)param_2._2_2_ - (int)unaff_DI,
                                   (uint *)((int)(int *)param_2 - (int)piVar13));
      puVar30 = puVar29;
    }
  }
  iVar19 = (int)piVar11 * 2;
  uVar10 = 0x1000;
  cVar9 = (char)((uint)puVar15 >> 8);
  cVar23 = (char)((uint)iVar19 >> 8);
  switch(piVar11) {
  case (int *)0x0:
    (&stack0x5055)[(int)piVar13] = (&stack0x5055)[(int)piVar13] + cVar23;
    *(int **)((char *)s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004 + 6) = piVar11;
    FUN_174e_20cb();
    FUN_174e_21d7();
    FUN_174e_3778();
    puStack_c = (uint *)0x1000;
    puStack_e = (uint *)0xae5c;
    FUN_1f48_089e();
    puStack_c = (uint *)0xae9f;
    FUN_174e_31f9();
    return (int *)0x0;
  case (int *)0x1:
    if (piVar26 != (int *)0x1) {
      out(0xb8,(char)piVar11);
                    /* WARNING: Bad instruction - Truncating control flow here */
      halt_baddata();
    }
    iVar19 = FUN_1f48_05ff();
    piVar13 = (int *)(iVar19 + -1);
    uVar10 = 0x1f48;
    puStack_c = (uint *)((char *)s_nothing_arrives__WHEW__5f81_053d + 3);
    puStack_e = (uint *)FUN_1f48_0c1d();
    puStack_c = puVar15;
    if (puStack_e == (uint *)0x0 && puVar15 == (uint *)0x0) {
      piStack_22 = (int *)CONCAT22(piStack_22._2_2_,(int *)((int)(int *)piStack_22 + -1));
      pcVar27 = (char *)0x0;
      puVar34 = (uint *)0x0;
      piVar24 = (int *)&stack0xfffe;
    }
    else {
      iVar19 = FUN_174e_0573();
      puVar29 = puStack_c;
      puVar30 = puStack_e;
      unaff_BP = (int *)0x0;
      if (iVar19 < 7) {
        FUN_3f51_41f9();
      }
      else {
        FUN_3f51_41f9();
      }
      uVar10 = 0x3f51;
      pcVar27 = (char *)((int)unaff_DI + -1);
      if (pcVar27 == (char *)0x0) {
        pbVar1 = (byte *)((int)puVar30 + 0x2b);
        puVar15 = (uint *)((uint)*(byte *)(puVar30 + 0x14) % 3);
        puVar30 = (uint *)(*(byte *)(puVar30 + 0x14) / 3 + 1);
        puVar29 = (uint *)(uint)*pbVar1;
        uVar10 = 0x1d01;
        puStack_c = (uint *)((char *)s_the_monster_can_see_again_5f81_05c1 + 2);
        FUN_1d01_172c();
      }
      *uStack_1a = (uint)*(byte *)((int)puVar30 + 0x2b);
      unaff_ES = (undefined2)((ulong)uStack_16 >> 0x10);
      *uStack_16 = (uint)*(byte *)(puVar30 + 0x16);
      puVar34 = (uint *)((long)uStack_16 << 0x10);
      puStack_c = (uint *)((char *)s_it_was_not_blind__5f81_05ef + 3);
      FUN_1f48_06a3();
      if (puStack_e != (uint *)0x0 || puStack_c != (uint *)0x0) {
        iVar19 = FUN_174e_0573();
        puStack_e[0x12] = iVar19 + DAT_5057_011e + 1;
        goto switchD_1000_51d4_caseD_8;
      }
      piStack_22 = (int *)CONCAT22(piStack_22._2_2_,(int *)((int)(int *)piStack_22 + -1));
    }
    goto LAB_1000_0089;
  case (int *)0x2:
switchD_1000_51d4_caseD_2:
    iVar19 = *(int *)((int)*(undefined4 *)(iVar19 + 0x15) + (int)param_3 * 2) * 0x10;
    uStack_1e = (uint *)CONCAT22((char *)s_stiletto_50ae_43ed + 2,(uint *)(iVar19 + 10));
    puStack_c = (uint *)*(undefined2 *)(iVar19 + 0x16);
    puStack_10 = (uint *)((char *)s_protect_from_good_5ca5_1e0b + 0xf);
    puStack_e = (uint *)uVar10;
    cVar9 = FUN_141d_1753();
    puStack_12 = (uint *)((ulong)uStack_26 >> 0x10);
    piVar4 = (int *)uStack_26 + 5;
    *(char *)piVar4 = (char)*piVar4 + cVar9;
    puStack_c = (uint *)*uStack_1e;
    puStack_e = (uint *)0x0;
    puStack_10 = (uint *)s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004;
    uStack_16 = (uint *)CONCAT22((int *)uStack_26,(uint *)0x141d);
    uStack_1a = (uint *)CONCAT22((char *)s_fear_5ca5_1e3c + 1,(uint *)uStack_1a);
    FUN_1d01_117a();
    uVar10 = 0x141d;
    goto LAB_1d01_1a50;
  case (int *)0x3:
    pcVar2 = (char *)((int)unaff_DI + iVar19 + 0xff);
    *pcVar2 = *pcVar2 + (char)piVar11;
    puVar15 = (uint *)CONCAT11(cVar9 + *(char *)((int)&param_1 + 2 + (int)unaff_DI),(char)puVar15);
    unaff_BP = piVar26;
    piVar24 = (int *)&stack0xfffe;
    break;
  case (int *)0x4:
    iVar19 = ((uint)piVar11 & 0xff) * (uint)bRam0005617b;
    piVar33 = (int *)CONCAT11((char)((uint)iVar19 >> 8) + cRam0005117b,(char)iVar19);
    while( true ) {
      puStack_c = (uint *)((char *)s_stiletto_50ae_43ed + 2);
      puVar30 = (uint *)puVar34;
      if ((puVar15 == (uint *)piVar14[1]) && (piVar33 == (int *)*piVar14)) break;
      piVar14 = (int *)((int)puVar15 + 0xf);
      puVar34 = (uint *)ZEXT24((char *)((int)puVar30 + 1U));
      if ((char *)s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004 + 0xf < (char *)((int)puVar30 + 1U))
      {
        pcRam00050c9e = (char *)s_you_must_have_two_potions__5f81_0601 + 0x14;
        return (int *)((char *)s_you_must_have_two_potions__5f81_0601 + 0x14);
      }
switchD_1000_51d4_caseD_f:
      puVar15 = (uint *)puStack_c[1];
      piVar33 = *(int **)CONCAT22(piVar33,puStack_c);
    }
    iVar19 = (int)puVar30 * 0xf;
    puStack_e = (uint *)0x6fa;
    puStack_c = (undefined2 *)(iVar19 + 0x105);
    FUN_1000_0539();
    *(undefined2 *)(iVar19 + 0x107) = 0;
    *(undefined2 *)(iVar19 + 0x105) = 0;
    puStack_c = puStack_e;
    puStack_e = puStack_10;
    puStack_10 = (uint *)puStack_10[3];
    puStack_12 = (uint *)0x71f;
    uVar32 = FUN_1000_056f();
    *(undefined2 *)(iVar19 + 0x10b) = (int)((ulong)uVar32 >> 0x10);
    *(undefined2 *)(iVar19 + 0x109) = (int)uVar32;
    *(undefined2 *)(iVar19 + 0x10d) = 0;
    return (int *)((int)puVar30 + 1);
  case (int *)0x5:
    do {
      piVar33 = unaff_DI;
      piVar4 = piVar13;
      piVar13 = (int *)((int)piVar13 + 1);
      iVar19 = *piVar4;
      *(char *)piVar33 = (char)iVar19;
      unaff_DI = (int *)((int)piVar33 + 1);
    } while ((char)iVar19 != '\0');
    return piVar33;
  case (int *)0x6:
    iVar19 = CONCAT11(cVar23 + cVar9,(char)iVar19);
    if (piVar26 != (int *)0x1) {
      return piVar11;
    }
    *(undefined2 *)(iVar19 + 0x314) = puVar15;
    *(undefined2 *)(iVar19 + 0x312) = piVar11;
    return (int *)((int)piVar13 + 1);
  case (int *)0x7:
    uVar10 = (undefined2)((ulong)uRam00050a02 >> 0x10);
    puVar22 = (undefined2 *)
              ((int)uRam00050a02 +
              *(int *)((int)DAT_5057_0108 + (int)unaff_DI * 400 + param_1._2_2_ * 8 + 4) * 4);
    puVar22[1] = unaff_SI;
    *puVar22 = 0x4fe3;
    while( true ) {
      uVar10 = (undefined2)((ulong)param_2 >> 0x10);
      piVar13 = (int *)param_2;
      if (*param_2 == 0 && piVar13[1] == 0) break;
      param_2 = *(int **)param_2;
    }
    piVar13[1] = unaff_SI;
    *param_2 = 0x4fe3;
    *(undefined2 *)0x4fe9 = uVar10;
    *(undefined2 *)0x4fe7 = piVar13;
    pbVar3 = (byte *)((int)DAT_5057_013b + (int)unaff_DI * 100 + param_1._2_2_ * 2 + 1);
    *pbVar3 = *pbVar3 | 1;
    return (int *)0x0;
  case (int *)0x8:
switchD_1000_51d4_caseD_8:
    puStack_c = (uint *)0x14;
    FUN_1af5_1f73();
    iVar19 = (int)(int *)DAT_5057_013f;
    puVar30 = puStack_e;
    puVar15 = puStack_c;
    while (*(int *)CONCAT22(puVar15,puVar30) != 0 || puVar30[1] != 0) {
      piVar4 = (int *)CONCAT22(puVar15,puVar30);
      puVar30 = (uint *)*(int **)piVar4;
      puVar15 = (uint *)((ulong)*(int **)piVar4 >> 0x10);
    }
    puVar30[1] = DAT_5057_013f._2_2_;
    *(int *)CONCAT22(puVar15,puVar30) = iVar19;
    if ((int *)DAT_5057_013f != (int *)0x0 || DAT_5057_013f._2_2_ != 0) {
      uVar10 = (undefined2)((ulong)*(undefined4 *)CONCAT22(puVar15,puVar30) >> 0x10);
      iVar19 = (int)*(undefined4 *)CONCAT22(puVar15,puVar30);
      *(undefined2 *)(iVar19 + 6) = puVar15;
      *(undefined2 *)(iVar19 + 4) = puVar30;
    }
    DAT_5057_013f._2_2_ = (int)puStack_c;
    DAT_5057_013f._0_2_ = (int *)puStack_e;
    if ((int)(uint *)uStack_1e <= (int)(int *)piStack_22 + 1) {
      return (int *)0x0;
    }
    return (int *)((int)(int *)piStack_22 + 1);
  case (int *)0x9:
    pcVar7 = (code *)swi(0x21);
    (*pcVar7)();
    pcVar7 = (code *)swi(0x21);
    s_You_run_into_the_wall__509f_004c._19_2_ = iVar19;
    s_You_run_into_the_wall__509f_004c._21_2_ = unaff_ES;
    (*pcVar7)();
    pcVar7 = (code *)swi(0x21);
    s_The_door_is_closed__509f_0063._0_2_ = iVar19;
    s_The_door_is_closed__509f_0063._2_2_ = unaff_ES;
    (*pcVar7)();
    pcVar7 = (code *)swi(0x21);
    s_The_door_is_closed__509f_0063._4_2_ = iVar19;
    s_The_door_is_closed__509f_0063._6_2_ = unaff_ES;
    piVar13 = (int *)(*pcVar7)();
    return piVar13;
  case (int *)0xa:
    return piVar11;
  case (int *)0xb:
    return piVar11;
  case (int *)0xc:
    if (puVar15 == (uint *)0x0 &&
        (char *)((int)puStack_10 + 0x7ceb) == (char *)(uint)((int)piVar11 < 0)) {
      return (int *)0x1;
    }
    puStack_c = (uint *)((char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
    puStack_e = (uint *)0x6;
    puStack_10 = (uint *)0x1000;
    puStack_12 = (uint *)0x501d;
    FUN_2bbc_1498();
    puStack_c = (uint *)0x2bbc;
    puStack_e = (uint *)0x502b;
    FUN_1f48_005f();
    puStack_c = (uint *)((char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
    puStack_e = (uint *)0x6;
    puStack_10 = (uint *)0x1f48;
    puStack_12 = (uint *)((char *)s_short_sword_50ae_438a + 2);
    FUN_2bbc_14ca();
    puStack_c = (uint *)((char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
    puStack_e = (uint *)0x6;
    puStack_10 = (uint *)0x2bbc;
    puStack_12 = (uint *)((char *)s_small_sword_50ae_4396 + 0xb);
    FUN_2bbc_14ca();
                    /* WARNING: Subroutine does not return */
    puStack_c = (uint *)0x2bbc;
    puStack_e = (uint *)((char *)s_sabre_50ae_43ae + 3);
    FUN_174e_030b();
  case (int *)0xd:
    puVar25 = (undefined1 *)&DAT_4fe3_02db;
    puVar21 = (undefined4 *)param_1;
    for (iVar19 = 8; iVar19 != 0; iVar19 = iVar19 + -1) {
      puVar6 = puVar21;
      puVar21 = (undefined4 *)((int)puVar21 + 1);
      puVar5 = puVar25;
      puVar25 = puVar25 + 1;
      *(undefined1 *)puVar6 = *puVar5;
    }
    return (int *)0x4fe3;
  case (int *)0xe:
                    /* WARNING: Bad instruction - Truncating control flow here */
    halt_baddata();
  case (int *)0xf:
    goto switchD_1000_51d4_caseD_f;
  }
code_r0x0001008f:
  uVar16 = (uint)((ulong)puVar34 >> 0x10);
  cVar9 = (char)((uint)unaff_BP >> 8);
  pcVar27 = (char *)0x200;
  ((char *)s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004 + 6)[0] = '\0';
  ((char *)s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004 + 6)[1] = '\x02';
LAB_1000_0097:
  uVar31._1_1_ = cVar9;
  uVar31._0_1_ = '\x04';
  unaff_DI = (int *)(((uint)pcVar27 >> 4) + 1);
  if (piVar24 < unaff_DI) {
LAB_1000_00a0:
    piVar13 = (int *)FUN_1000_01aa();
    return piVar13;
  }
LAB_1000_00a3:
  pcRam00050a79 = (char *)((int)unaff_DI + (int)puVar15);
  uVar20 = (int)pcRam00050a79 - s_A_trap_went_off__509f_0077._4_2_;
  pcVar7 = (code *)swi(0x21);
  pcRam00050a7d = pcRam00050a79;
  (*pcVar7)();
  *(undefined2 *)((uVar16 << ((byte)uVar31 & 0x1f)) + -2) = uVar10;
  (*pcRam00051124)();
  FUN_1000_3da8();
  FUN_1000_3ea6();
  pcVar7 = (code *)swi(0x1a);
  (*pcVar7)();
  s_A_trap_went_off__509f_0077._12_2_ = extraout_DX_00;
  s_A_trap_went_off__509f_0077._14_2_ = uVar31;
  (*pcRam00051128)();
  uVar16 = s_The_door_is_closed__509f_0063._10_2_;
  FUN_141d_0003();
  puStack_c = (uint *)0x103;
  FUN_4c30_0016();
  puStack_c = (uint *)0x10d;
  FUN_1000_0168();
  puStack_c = (uint *)((int)(undefined2 *)&DAT_4fe3_0111 + 1);
  (*pcRam00000736)();
  pcVar7 = (code *)swi(0x21);
  (*pcVar7)();
  pcVar27 = (char *)0x0;
  FUN_1000_01a2();
switchD_1000_a113_caseD_0:
  cVar9 = FUN_1000_0103();
  *(char *)(uVar20 + (int)piVar13) = *(char *)(uVar20 + (int)piVar13) + cVar9;
  piVar13 = (int *)&DAT_4fe3_040a;
  *(undefined1 *)&DAT_4fe3_040a = 0;
  do {
    piVar13 = (int *)((int)piVar13 + -1);
    *(char *)piVar13 = (char)((ulong)uVar16 % 10) + '0';
    uVar16 = uVar16 / 10;
  } while (uVar16 != 0);
  return piVar13;
LAB_174e_2ab9:
  if (aiStack_c98[(int)(unaff_DI + (int)piVar13 * 10)] != 1) goto LAB_174e_2def;
  aiStack_642[iStack_658] = (int)piVar13 * 9;
  if (aiStack_642[iStack_658] < 0x2d) {
    iVar19 = aiStack_642[iStack_658];
  }
  else {
    iVar19 = 0x2c;
  }
  aiStack_642[iStack_658] = iVar19;
  if (aiStack_642[iStack_658] < 7) {
    iStack_652 = 6;
  }
  else {
    iStack_652 = aiStack_642[iStack_658];
  }
  aiStack_642[iStack_658] = iStack_652;
  aiStack_322[iStack_658] = (int)unaff_DI * 0xd;
  if (aiStack_322[iStack_658] < 0x5f) {
    iVar19 = aiStack_322[iStack_658];
  }
  else {
    iVar19 = 0x5e;
  }
  aiStack_322[iStack_658] = iVar19;
  if (aiStack_322[iStack_658] < 7) {
    iStack_654 = 6;
  }
  else {
    iStack_654 = aiStack_322[iStack_658];
  }
  puVar15 = (uint *)(iStack_658 * 2);
  aiStack_322[iStack_658] = iStack_654;
  uVar16 = (uint)((ulong)puVar34 >> 0x10);
  puVar34 = (uint *)((ulong)uVar16 << 0x10);
  iStack_656 = FUN_174e_0573();
  uVar31._0_1_ = '\t';
  uVar31._1_1_ = '\0';
  piVar33 = (int *)(iStack_656 + -1);
  if (piVar33 < (char *)s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004 + 5) goto LAB_174e_2c2f;
  goto LAB_174e_2def;
LAB_174e_2c2f:
  uVar20 = (int)piVar33 * 2;
  uVar10 = 0x1000;
  switch(piVar33) {
  case (int *)0x0:
    goto switchD_1000_a113_caseD_0;
  case (int *)0x1:
    if ((*(uint *)(uVar20 + 0x1f) & 0x8000) == 0) {
      while ((puStack_e[8] & 1) != 0) {
        piVar4 = (int *)CONCAT22(puStack_c,puStack_e);
        puStack_e = (uint *)*(int **)piVar4;
        puStack_c = (uint *)((ulong)*(int **)piVar4 >> 0x10);
      }
    }
    else {
      while ((*(int *)CONCAT22(puStack_c,puStack_e) != 0 || puStack_e[1] != 0 &&
             ((*(uint *)((int)*(undefined4 *)CONCAT22(puStack_c,puStack_e) + 0x10) & 0x10) != 0))) {
        do {
          piVar4 = (int *)CONCAT22(puStack_c,puStack_e);
          puStack_c = (uint *)((ulong)*(int **)piVar4 >> 0x10);
          puStack_e = (uint *)*(int **)piVar4;
        } while ((puStack_e[8] & 1) != 0);
      }
    }
    if (*(int *)CONCAT22(puStack_c,puStack_e) != 0 || puStack_e[1] != 0) {
      uVar10 = *(undefined2 *)((undefined4 *)param_1 + 1);
      uVar31 = (undefined2)((ulong)*(undefined4 *)CONCAT22(puStack_c,puStack_e) >> 0x10);
      iVar19 = (int)*(undefined4 *)CONCAT22(puStack_c,puStack_e);
      *(undefined2 *)(iVar19 + 6) = *(undefined2 *)((int)(undefined4 *)param_1 + 6);
      *(undefined2 *)(iVar19 + 4) = uVar10;
    }
    uVar10 = (undefined2)((ulong)DAT_5057_0108 >> 0x10);
    uVar31 = (undefined2)((ulong)uRam000509fa >> 0x10);
    puVar22 = (undefined2 *)
              ((int)uRam000509fa +
              *(int *)((int)DAT_5057_0108 + (uint)*(byte *)((int)(undefined4 *)param_1 + 0xd) * 400
                      + (uint)*(byte *)((int)(undefined4 *)param_1 + 0xe) * 8) * 4);
    if ((puVar22[1] == param_1._2_2_) && ((undefined4 *)*puVar22 == (undefined4 *)param_1)) {
      piVar4 = (int *)(puStack_e + 1);
      iVar19 = *(int *)CONCAT22(puStack_c,puStack_e);
      puStack_c = (uint *)((int)DAT_5057_0108 +
                          (uint)*(byte *)((int)(undefined4 *)param_1 + 0xd) * 400);
      piVar13 = (int *)((int)uRam000509fa +
                       puStack_c[(uint)*(byte *)((int)(undefined4 *)param_1 + 0xe) * 4] * 4);
      piVar13[1] = *piVar4;
      *piVar13 = iVar19;
      if (*(int *)CONCAT22(puStack_c,puStack_e) == 0 && puStack_e[1] == 0) {
        *(undefined2 *)
         ((int)DAT_5057_0108 + (uint)*(byte *)((int)(undefined4 *)param_1 + 0xd) * 400 +
         (uint)*(byte *)((int)(undefined4 *)param_1 + 0xe) * 8) = 0;
      }
    }
    if (*(int *)((undefined4 *)param_1 + 1) != 0 || *(int *)((int)(undefined4 *)param_1 + 6) != 0) {
      iVar19 = *(int *)CONCAT22(puStack_c,puStack_e);
      piVar4 = (int *)((undefined4 *)param_1)[1];
      ((int *)piVar4)[1] = puStack_e[1];
      *piVar4 = iVar19;
    }
    puStack_e[1] = 0;
    *(int *)CONCAT22(puStack_c,puStack_e) = 0;
    *(undefined2 *)((int)(undefined4 *)param_1 + 6) = 0;
    *(undefined2 *)((undefined4 *)param_1 + 1) = 0;
    puStack_e = (uint *)(undefined4 *)param_1;
    puStack_c = (uint *)param_1._2_2_;
    while (puStack_e != (uint *)0x0 || puStack_c != (uint *)0x0) {
      puVar6 = (undefined4 *)CONCAT22(puStack_c,puStack_e);
      *(undefined1 *)((int)puStack_e + 0xd) = 0;
      *(undefined1 *)((int)puStack_e + 0xe) = 0;
      puStack_c = (uint *)((ulong)*puVar6 >> 0x10);
      puStack_e = (uint *)(undefined4 *)*puVar6;
    }
    return (int *)0x0;
  case (int *)0x2:
    puVar34 = (uint *)CONCAT22(uVar16,unaff_SS);
    piVar4 = (int *)(CONCAT11((char)(uVar20 >> 8) + '\t',(char)uVar20) + (int)piVar13);
    *piVar4 = *piVar4 + -1;
    FUN_1000_0125();
    uVar31 = (undefined2)((ulong)ram0x00050a65 >> 0x10);
    piVar26 = (int *)ram0x00050a65;
    uVar16 = 0x7fff;
    piVar33 = piVar26;
    do {
      iVar19 = s_A_trap_went_off__509f_0077._10_2_;
      if (((*piVar33 == 0x3738) && ((char)piVar33[1] == '=')) &&
         (iVar19 = s_A_trap_went_off__509f_0077._10_2_ + 1,
         ((byte)((uint)piVar33[1] >> 8) & 0xdf) == 0x59)) {
        iVar19 = s_A_trap_went_off__509f_0077._10_2_ + 2;
      }
      do {
        s_A_trap_went_off__509f_0077._10_2_ = iVar19;
        if (uVar16 == 0) break;
        uVar16 = uVar16 - 1;
        piVar4 = piVar33;
        piVar33 = (int *)((int)piVar33 + 1);
        iVar19 = s_A_trap_went_off__509f_0077._10_2_;
      } while ((char)ram0x00050a65 != (char)*piVar4);
      if (uVar16 == 0) goto LAB_1000_00a0;
      piVar26 = (int *)((int)piVar26 + 1);
    } while ((char)*piVar33 != (char)ram0x00050a65);
    ram0x00050a65 = (int *)CONCAT22(uVar31,(int *)-(uVar16 | 0x8000));
    unaff_BP = (int *)0x0;
    s_A_trap_went_off__509f_0077._2_2_ = (int)piVar26 * 4 + 0x10U & 0xfff0;
    unaff_ES._0_1_ = -1;
    unaff_ES._1_1_ = 'b';
    puVar15 = unaff_SS;
    piVar24 = (int *)(&stack0xfffe + -(int)unaff_SS);
    pcVar27 = DAT_62ff_000a;
LAB_1000_0089:
    uVar16 = (uint)((ulong)puVar34 >> 0x10);
    cVar9 = (char)((uint)unaff_BP >> 8);
    if (pcVar27 < (char *)0x200) goto code_r0x0001008f;
    goto LAB_1000_0097;
  case (int *)0x3:
    return piVar33;
  case (int *)0x4:
    return piVar33;
  case (int *)0x5:
    iVar28 = (int)((ulong)piStack_22 >> 0x10);
    piVar13 = (int *)piStack_22;
    piVar13[8] = piVar13[8] | 1;
    puVar15 = (uint *)((ulong)uStack_26 >> 0x10);
    piVar33 = (int *)uStack_26;
    piVar33[3] = iVar28;
    piVar33[2] = (int)piVar13;
    iVar19 = *piStack_22;
    piVar33[1] = piVar13[1];
    *uStack_26 = iVar19;
    if (*uStack_26 != 0 || piVar33[1] != 0) {
      piVar33[8] = piVar33[8] | 1;
      uVar10 = (undefined2)((ulong)*(undefined4 *)uStack_26 >> 0x10);
      iVar19 = (int)*(undefined4 *)uStack_26;
      *(undefined2 *)(iVar19 + 6) = puVar15;
      *(undefined2 *)(iVar19 + 4) = piVar33;
    }
    piVar13[1] = (int)puVar15;
    *piStack_22 = (int)piVar33;
    piVar33[4] = (int)unaff_DI;
    uVar10 = (undefined2)((ulong)uStack_2e >> 0x10);
    iVar19 = (int)uStack_2e;
    *(undefined1 *)((int)piVar33 + 0xb) = *(undefined1 *)(iVar19 + 0x14);
    *(undefined1 *)(piVar33 + 6) = *(undefined1 *)(iVar19 + 0x13);
    *(undefined1 *)((int)piVar33 + 0xf) = param_2._0_1_;
    *(undefined1 *)((int)piVar33 + 0x13) = param_1._0_1_;
    *(undefined1 *)(piVar33 + 9) = param_1._2_1_;
    piVar13 = (int *)0x1000;
    if ((*(uint *)(iVar19 + 0x1f) & 0x200) != 0) {
      puStack_c = (uint *)*(undefined2 *)(iVar19 + 8);
      piVar13 = (int *)0x141d;
      puStack_10 = (uint *)((char *)s_line_of_lightning_5ca5_1d41 + 5);
      puStack_e = (uint *)(int *)0x1000;
      puStack_c = (uint *)FUN_141d_1753();
      puStack_e = (uint *)0x0;
      puStack_10 = (uint *)&DAT_4fe3_040a;
      puStack_12 = uStack_26._2_2_;
      uStack_16 = (uint *)CONCAT22((int *)uStack_26,(uint *)0x141d);
      uStack_1a = (uint *)CONCAT22((char *)s_detect_good_5ca5_1d61 + 6,(uint *)uStack_1a);
      FUN_1d01_117a();
    }
    if ((int)param_3 < 0) {
      puStack_c = (uint *)(undefined2)uStack_2e;
      puStack_10 = (uint *)((char *)s_sheet_of_cold_5ca5_1d7a + 1);
      puStack_e = (uint *)piVar13;
      iVar19 = FUN_1d01_1249();
      if (iVar19 == 0) {
        param_3 = (undefined1 *)0x0;
      }
      else {
        puStack_c = (uint *)((char *)s_sheet_of_fire_5ca5_1d89 + 1);
        iVar19 = FUN_174e_0573();
        param_3 = (undefined1 *)((iVar19 + -1) * 2);
      }
    }
    uVar10 = (undefined2)((ulong)uStack_2e >> 0x10);
    uVar31 = (undefined2)((ulong)uStack_26 >> 0x10);
    if (*(char *)((int)uStack_2e + 0x13) == '\0') {
      *(undefined1 *)((int *)uStack_26 + 5) = 10;
    }
    else {
      uVar16 = (uint)*(byte *)((int)uStack_2e + 0x13);
      puVar15 = (uint *)(uVar16 % 10);
      *(char *)((int *)uStack_26 + 5) = (char)((ulong)uVar16 / 10) + '\x02';
    }
    uVar10 = 0x174e;
    puStack_c = (uint *)((char *)s_invisible_5ca5_1dc9 + 1);
    cVar9 = FUN_174e_0573();
    *(char *)((int *)uStack_26 + 5) = (char)((int *)uStack_26)[5] + cVar9;
    unaff_ES = (undefined2)((ulong)uStack_2e >> 0x10);
    iVar19 = (int)uStack_2e;
    if (*(int *)(iVar19 + 0x15) != 0 || *(int *)(iVar19 + 0x17) != 0)
    goto switchD_1000_51d4_caseD_2;
LAB_1d01_1a50:
    uVar31 = uVar10;
    if ((*(uint *)((int)uStack_2e + 0x1f) & 0x800) != 0) {
      puStack_c = (uint *)0x0;
      uVar31 = 0x141d;
      puStack_10 = (uint *)((char *)s_acid_cloud_5ca5_1e56 + 9);
      puStack_e = (uint *)uVar10;
      puStack_c = (uint *)FUN_141d_1753();
      puStack_e = (uint *)0x0;
      puStack_10 = (uint *)((char *)s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004 + 6);
      puStack_12 = uStack_26._2_2_;
      uStack_16 = (uint *)CONCAT22((int *)uStack_26,(uint *)0x141d);
      uStack_1a = (uint *)CONCAT22((char *)s_see_in_dark_5ca5_1e79 + 2,(uint *)uStack_1a);
      FUN_1d01_117a();
    }
    uVar10 = (undefined2)((ulong)uStack_2e >> 0x10);
    if ((*(uint *)((int)uStack_2e + 0x1f) & 0x400) == 0) {
      ((int *)uStack_26)[8] = ((int *)uStack_26)[8] | 8;
    }
    if (((int)(undefined4 *)param_1 < 4) || (6 < (int)(undefined4 *)param_1)) {
      if ((*(uint *)((int)uStack_2e + 0x1f) & 0x200) != 0) {
        uVar31 = 0x174e;
        puStack_c = (uint *)((char *)s_tame_monster_5ca5_1ea9 + 0xc);
        iVar19 = FUN_174e_0573();
        if (iVar19 < 0xe) {
          ((int *)uStack_26)[8] = ((int *)uStack_26)[8] | 0x200;
          if ((int)unaff_DI < 3) {
            puStack_c = (uint *)0x0;
          }
          else {
            puVar15 = (uint *)((int)unaff_DI % 4);
            puStack_c = (uint *)((char *)s_cold_ball_5ca5_1ed1 + 10);
            puStack_c = (uint *)FUN_174e_0573();
          }
          puStack_e = (uint *)0x0;
          puStack_10 = (uint *)0x9b;
          puStack_12 = uStack_26._2_2_;
          uStack_16 = (uint *)CONCAT22((int *)uStack_26,(uint *)0x174e);
          uStack_1a = (uint *)CONCAT22((char *)s_cure_blindness_5ca5_1eec + 0xb,(uint *)uStack_1a);
          FUN_1d01_117a();
          uVar31 = 0x174e;
          puStack_c = (uint *)((char *)s_exorcise_5ca5_1efc + 7);
          iVar19 = FUN_174e_0573();
          if (iVar19 < 0xb) goto LAB_1d01_1d2d;
        }
      }
      if ((*(uint *)((int)uStack_2e + 0x1d) & 0x400) != 0) {
        uVar31 = 0x174e;
        puStack_c = (uint *)((char *)s_levitate_5ca5_1f22 + 1);
        iVar19 = FUN_174e_0573();
        if (iVar19 < 0xe) {
          ((int *)uStack_26)[8] = ((int *)uStack_26)[8] | 0x100;
          if ((int)unaff_DI < 3) {
            puStack_c = (uint *)0x0;
          }
          else {
            puStack_c = (uint *)((char *)s_strike_5ca5_1f44 + 3);
            iVar19 = FUN_174e_0573();
            puVar15 = (uint *)((int)unaff_DI % 3);
            puStack_c = (uint *)((iVar19 + (int)unaff_DI / 3) * 2);
          }
          puStack_e = (uint *)0x0;
          puStack_10 = (uint *)0x99;
          puStack_12 = uStack_26._2_2_;
          uStack_16 = (uint *)CONCAT22((int *)uStack_26,0x174e);
          uStack_1a = (uint *)CONCAT22((char *)s_entangle_5ca5_1f67 + 8,(uint *)uStack_1a);
          FUN_1d01_117a();
          if ((int)unaff_DI < 3) {
            puStack_c = (uint *)0x0;
          }
          else {
            puVar15 = (uint *)((int)unaff_DI % 3);
            puStack_c = (uint *)((char *)s_move_to_target_5ca5_1f80 + 9);
            puStack_c = (uint *)FUN_174e_0573();
          }
          puStack_e = (uint *)0x0;
          puStack_10 = (uint *)0x9a;
          puStack_12 = uStack_26._2_2_;
          uStack_16 = (uint *)CONCAT22((int *)uStack_26,(uint *)0x174e);
          uStack_1a = (uint *)CONCAT22((char *)s_fire_resistant_5ca5_1fa5,(uint *)uStack_1a);
          FUN_1d01_117a();
          uVar31 = 0x174e;
          puStack_c = (uint *)((char *)s_fire_resistant_5ca5_1fa5 + 0xc);
          iVar19 = FUN_174e_0573();
          if (iVar19 < 0xb) goto LAB_1d01_1d2d;
        }
      }
      if (param_4 < 0) {
        puStack_c = (uint *)(undefined2)uStack_2e;
        puStack_10 = (uint *)((char *)s_cold_resistant_5ca5_1fc1 + 10);
        puStack_e = (uint *)uVar31;
        iVar19 = FUN_1d01_12d3();
        if (iVar19 == 0) goto LAB_1d01_1d2d;
        uVar31 = 0x174e;
        puStack_c = (uint *)((char *)s_resist_lightning_5ca5_1fd0 + 0xd);
        FUN_174e_0573();
        puStack_c = (uint *)(undefined2)uStack_2e;
        puStack_e = (uint *)0x174e;
        puStack_10 = (uint *)((char *)s_lightning_resistant_5ca5_1fe2 + 9);
        param_4 = FUN_1d01_134d();
      }
      uVar32 = *(undefined4 *)((int)uStack_2e + 0x19);
      uVar10 = (undefined2)((ulong)uVar32 >> 0x10);
      for (puVar30 = (uint *)((int)uVar32 + param_4 * 2); *(uint *)CONCAT22(uVar10,puVar30) != 0;
          puVar30 = puVar30 + 1) {
        lVar8 = (ulong)*(uint *)CONCAT22(uVar10,puVar30) * 10;
        puVar15 = (uint *)((ulong)lVar8 >> 0x10);
        uStack_1a = (uint *)CONCAT22((char *)s_stiletto_50ae_43ed + 2,(uint *)((int)lVar8 + 0x676));
        while( true ) {
          if ((uint *)uStack_1a == (uint *)0x0 && uStack_1a._2_2_ == (uint *)0x0) break;
          puStack_c = (uint *)unaff_DI;
          if ((*uStack_1a & 0x8000) == 0) {
            puStack_c = (uint *)((uint *)uStack_1a)[3];
          }
          if ((*uStack_1a & 0x8000) == 0) {
            puStack_e = (uint *)0x0;
            puVar30 = puVar15;
          }
          else {
            lVar8 = (ulong)(*uStack_1a & 0x7fff) * 0x21;
            puStack_e = (uint *)*(undefined2 *)((int)lVar8 + 0xb);
            puVar30 = (uint *)((ulong)lVar8 >> 0x10);
          }
          puStack_10 = (uint *)*uStack_1a;
          uStack_16 = (uint *)CONCAT22(0xec9c,(uint *)uStack_16);
          puStack_12 = (uint *)uVar31;
          puStack_c = (uint *)FUN_31b3_00f9();
          if (((uint *)uStack_1a)[4] == 0) {
            uVar10 = 0;
            puStack_10 = (uint *)((int *)uStack_26 + 10);
            puStack_e = uStack_26._2_2_;
            puStack_12 = (uint *)0x31b3;
            uVar31 = 0x1d01;
            uStack_16 = (uint *)CONCAT22((char *)s_stupidity_5ca5_20d8 + 8,puStack_c);
            puVar15 = uStack_26._2_2_;
            FUN_1d01_1e0b();
            uStack_1a = (uint *)0x0;
          }
          else {
            uVar10 = 1;
            puStack_10 = (uint *)((int *)uStack_26 + 10);
            puStack_e = uStack_26._2_2_;
            puStack_12 = (uint *)0x31b3;
            uVar31 = 0x1d01;
            uStack_16 = (uint *)CONCAT22((char *)s_slowness_5ca5_20a7,puStack_c);
            FUN_1d01_1e0b();
            lVar8 = (ulong)((uint *)uStack_1a)[4] * 10;
            puVar15 = (uint *)((ulong)lVar8 >> 0x10);
            uStack_1a = (uint *)CONCAT22((char *)s_stiletto_50ae_43ed + 2,
                                         (uint *)((int)lVar8 + 0x676));
          }
        }
      }
    }
    uStack_2e = 0;
LAB_1d01_1d2d:
    uVar10 = (undefined2)((ulong)uStack_26 >> 0x10);
    piVar13 = (int *)uStack_26;
    puStack_e = (uint *)uVar31;
    if ((piVar13[8] & 0x200U) == 0) {
      if ((piVar13[8] & 0x100U) == 0) {
        return (int *)piStack_22;
      }
      puStack_c = (uint *)piVar13[10];
      puStack_10 = (uint *)((char *)s_summon_demon_5ca5_217a + 7);
      uVar16 = FUN_141d_2648();
      uVar16 = (uint)puVar15 | uVar16;
      if (uVar16 == 0) {
        return (int *)piStack_22;
      }
      puStack_c = (uint *)((int *)uStack_26)[10];
      puStack_e = (uint *)0x141d;
      puStack_10 = (uint *)((char *)s_paralyze_resistant_5ca5_2199 + 3);
      iVar19 = FUN_141d_2648();
      uStack_16 = (uint *)CONCAT22(uVar16,iVar19);
      uVar20 = uVar16;
      if (iVar19 != 0 || uVar16 != 0) {
        lVar8 = (ulong)*(uint *)(iVar19 + 0x12) * 0xffff;
        uVar20 = (uint)((ulong)lVar8 >> 0x10);
        *(undefined2 *)(iVar19 + 0x12) = (int)lVar8;
      }
      puStack_c = (uint *)((int *)uStack_26)[10];
      puStack_e = (uint *)0x141d;
      puStack_10 = (uint *)((char *)s_see_through_walls_5ca5_21c8 + 5);
      uStack_16._0_2_ = (uint *)FUN_141d_2648();
      uStack_16._2_2_ = uVar20;
    }
    else {
      puStack_c = (uint *)piVar13[10];
      puStack_10 = (uint *)((char *)s_teleport_to_me_5ca5_212d + 0xc);
      uVar16 = FUN_141d_2648();
      uVar16 = (uint)puVar15 | uVar16;
      if (uVar16 == 0) {
        return (int *)piStack_22;
      }
      puStack_c = (uint *)((int *)uStack_26)[10];
      puStack_e = (uint *)0x141d;
      puStack_10 = (uint *)((char *)s_vampregain_5ca5_2154 + 3);
      uStack_16._0_2_ = (uint *)FUN_141d_2648();
      uStack_16._2_2_ = uVar16;
    }
    if ((uint *)uStack_16 != (uint *)0x0 || uStack_16._2_2_ != 0) {
      *(int *)((int)(uint *)uStack_16 + 0x12) = -*(int *)((int)(uint *)uStack_16 + 0x12);
    }
    return (int *)piStack_22;
  case (int *)0x6:
    break;
  case (int *)0x7:
    *(uint *)(&stack0x0d4a + (int)piVar13) = *(uint *)(&stack0x0d4a + (int)piVar13) | uVar20;
    while( true ) {
      param_3 = (undefined1 *)
                ((*(int *)0x9a9 * in_stack_00000000) / 2 + (DAT_6194_09a9 / 2 + 5) * 2);
      param_2 = (int *)CONCAT22(DAT_6194_0993 << 5,uVar10);
      param_1 = (undefined4 *)CONCAT22((char *)s_lockpick_50ae_5075 + 7,(undefined4 *)param_1);
      FUN_1000_11c6();
      iVar19 = (in_stack_00000000 + 1) * 4;
      param_3 = (undefined1 *)*(undefined2 *)(iVar19 + 0x70);
      param_2 = (int *)CONCAT22(*(undefined2 *)(iVar19 + 0x6e),DAT_6194_099d);
      param_1 = (undefined4 *)0x10005d4c;
      FUN_4625_0d4c();
      in_stack_00000000 = in_stack_00000000 + 2;
      if (0x23 < in_stack_00000000) break;
      param_3 = (undefined1 *)
                ((DAT_6194_09a9 * in_stack_00000000) / 2 + (DAT_6194_09a9 / 2 + 5) * 2);
      param_2 = (int *)CONCAT22(DAT_6194_0993 * 6,0x4625);
      param_1 = (undefined4 *)CONCAT22((char *)s_grey_orb_50ae_501e + 2,(undefined4 *)param_1);
      FUN_1000_11c6();
      param_3 = (undefined1 *)*(undefined2 *)(in_stack_00000000 * 4 + 0x70);
      param_2 = (int *)CONCAT22(*(undefined2 *)(in_stack_00000000 * 4 + 0x6e),DAT_6194_099d);
      uVar10 = 0x4625;
      param_1 = (undefined4 *)0x10005cef;
      FUN_4625_0d4c();
      param_3 = (undefined1 *)0x6194;
    }
    param_3 = (undefined1 *)((DAT_6194_09a9 / 2 + 5) * 0x15);
    param_2 = (int *)CONCAT22(DAT_6194_0993 * 0x14,0x4625);
    param_1 = (undefined4 *)CONCAT22((char *)s_room_floor_50ae_50cb + 10,(undefined4 *)param_1);
    FUN_1000_11c6();
    param_3 = (undefined1 *)0x1000;
    param_2 = (int *)CONCAT22((char *)s_boundry_wall_50ae_50db + 1,(int *)param_2);
    FUN_4874_0638();
    param_3 = (undefined1 *)&DAT_50ae_3bc4;
    param_2 = (int *)CONCAT22((char *)s_boundry_wall_50ae_50db + 6,(int *)param_2);
    FUN_4625_1e68();
    param_3 = (undefined1 *)0x4625;
    param_2 = (int *)CONCAT22((char *)s_boundry_wall_50ae_50db + 0xb,(int *)param_2);
    FUN_1000_109d();
    param_3 = (undefined1 *)0x1000;
    param_2 = (int *)CONCAT22((char *)s_low_wall_50ae_50e8 + 3,(int *)param_2);
    FUN_4625_0f4d();
    param_3 = (undefined1 *)0x1;
    param_2 = (int *)CONCAT22(iRam00050b06,iRam00050b04);
    param_1 = (undefined4 *)0x46255dab;
    FUN_141d_1816();
    param_3 = (undefined1 *)uRam00050b35;
    param_2 = (int *)CONCAT22(uRam00050b33,0x4625);
    param_1 = (undefined4 *)CONCAT22((char *)s_pile_of_bricks_50ae_5100 + 0xb,(undefined4 *)param_1)
    ;
    FUN_4874_000a();
    param_3 = (undefined1 *)&DAT_50ae_3bc4;
    param_2 = (int *)CONCAT22((char *)s_debris_50ae_510f + 3,(int *)param_2);
    FUN_4874_0059();
    return (int *)0x0;
  case (int *)0x8:
    pbVar3 = (byte *)((int)piVar33 * 3 + 1);
    *pbVar3 = *pbVar3 & 0xfe;
    uVar31 = (undefined2)((ulong)param_2 >> 0x10);
    piVar13 = (int *)param_2;
    *(char *)((int)DAT_5057_013b + (uint)*(byte *)((int)piVar13 + 0x2b) * 100 +
             (uint)*(byte *)(piVar13 + 0x16) * 2) = (char)piVar13[0x17];
    if (((*(byte *)(piVar13 + 0x18) & 0x10) == 0) && ((*(byte *)(piVar13 + 0x18) & 0x20) == 0)) {
      uVar32 = *(undefined4 *)
                ((int)uRam000509fa +
                *(int *)((int)DAT_5057_0108 + (int)(undefined4 *)param_1 * 400 + param_1._2_2_ * 8)
                * 4);
      iVar28 = (int)((ulong)uVar32 >> 0x10);
      iVar19 = (int)uVar32;
      while( true ) {
        puStack_10 = (uint *)uVar10;
        if (iVar19 == 0 && iVar28 == 0) break;
        uVar31 = uVar10;
        if (((int *)DAT_5057_0145 == param_2._2_2_) && (DAT_5057_0143 == (int *)param_2)) {
          puStack_c = (uint *)*(undefined2 *)0x474;
          puStack_e = (uint *)*(undefined2 *)0x472;
          uVar31 = 0x141d;
          puStack_12 = (uint *)((char *)s_No_applicable_objects_5a14_15a1 + 0xe);
          FUN_141d_3151();
        }
        piVar13 = (int *)param_2;
        puStack_c = (uint *)*(undefined2 *)0x407;
        puStack_e = (uint *)*(undefined2 *)0x405;
        uVar10 = 0x141d;
        puStack_12 = (uint *)((char *)s_In_hand__5a14_15c3 + 9);
        puStack_10 = (uint *)uVar31;
        FUN_141d_3151();
        iVar28 = (int)((ulong)*(undefined4 *)CONCAT22(piVar13,(undefined4 *)0x3f1) >> 0x10);
        iVar19 = (int)*(undefined4 *)CONCAT22(piVar13,(undefined4 *)0x3f1);
      }
      uVar32 = *(undefined4 *)
                ((int)uRam00050a02 +
                *(int *)((int)DAT_5057_0108 + (int)(undefined4 *)param_1 * 400 + param_1._2_2_ * 8 +
                        4) * 4);
      iVar19 = (int)((ulong)uVar32 >> 0x10);
      if ((int)uVar32 != 0 || iVar19 != 0) {
        if (((int *)DAT_5057_0145 == param_2._2_2_) && (DAT_5057_0143 == (int *)param_2)) {
          puStack_e = (uint *)param_2._2_2_;
          uVar10 = 0x141d;
          puStack_12 = (uint *)((char *)s_cannot_read_while_flying__5a14_1638 + 0x15);
          puStack_c = (uint *)iVar19;
          FUN_141d_3151();
        }
        puStack_e = (uint *)param_2._2_2_;
        puStack_12 = (uint *)((char *)s_it_disintegrates_after_being_rea_5a14_165f + 6);
        puStack_10 = (uint *)uVar10;
        puStack_c = (uint *)iVar19;
        FUN_141d_3151();
      }
    }
    return (int *)0x0;
  }
  goto LAB_1000_00a3;
LAB_174e_2e9d:
  do {
    iVar12 = FUN_4eff_001e();
    iStack_650 = iVar12 % 0x60 + 2;
    puVar30 = (uint *)0x4eff;
    iVar12 = FUN_4eff_001e();
    iStack_64e = iVar12 % 0x2e + 2;
  } while (*(int *)((int)DAT_5057_0108 + iStack_650 * 400 + iStack_64e * 8 + 6) != 2);
  puStack_c = (uint *)aiStack_642[iStack_658];
  puStack_e = (uint *)aiStack_322[iStack_658];
  puStack_10 = (uint *)0x4eff;
  puStack_12 = (uint *)0xa3fd;
  FUN_174e_0664();
  local_978[iVar28 + iVar19 * 0x14] = 1;
LAB_174e_2f56:
  iStack_658 = 0;
  for (iVar19 = 0; iVar19 < iStack_646; iVar19 = iVar19 + 1) {
    for (iVar28 = 0; iVar28 < iStack_644; iVar28 = iVar28 + 1) {
      if ((aiStack_c98[iVar28 + iVar19 * 0x14] == 1) && (local_978[iVar28 + iVar19 * 0x14] == 0)) {
        iStack_64a = -1;
        iStack_64c = 0;
        for (iStack_650 = 0; iStack_650 < iStack_646; iStack_650 = iStack_650 + 1) {
          for (iStack_64e = 0; iStack_64e < iStack_644; iStack_64e = iStack_64e + 1) {
            if (((aiStack_c98[iStack_64e + iStack_650 * 0x14] == 1) &&
                (local_978[iStack_64e + iStack_650 * 0x14] == 1)) &&
               ((iStack_64a == -1 ||
                (uVar16 = aiStack_322[iStack_64c] - aiStack_322[iStack_658] >> 0xf,
                uVar20 = aiStack_642[iStack_64c] - aiStack_642[iStack_658] >> 0xf,
                uVar17 = aiStack_322[iStack_64a] - aiStack_322[iStack_658] >> 0xf,
                puStack_c = (uint *)(iStack_658 * 2),
                uVar18 = aiStack_642[iStack_64a] - aiStack_642[iStack_658] >> 0xf,
                (int)(((aiStack_322[iStack_64c] - aiStack_322[iStack_658] ^ uVar16) - uVar16) +
                     ((aiStack_642[iStack_64c] - aiStack_642[iStack_658] ^ uVar20) - uVar20)) <
                (int)(((aiStack_322[iStack_64a] - aiStack_322[iStack_658] ^ uVar17) - uVar17) +
                     ((aiStack_642[iStack_64a] - aiStack_642[iStack_658] ^ uVar18) - uVar18)))))) {
              iStack_64a = iStack_64c;
            }
            iStack_64c = iStack_64c + 1;
          }
        }
        puStack_c = (uint *)aiStack_642[iStack_658];
        puStack_e = (uint *)aiStack_322[iStack_658];
        puStack_12 = (uint *)0xa63e;
        puStack_10 = puVar30;
        FUN_174e_0664();
      }
      iStack_658 = iStack_658 + 1;
    }
  }
  if (0x14 < DAT_5057_0120) {
    FUN_174e_27bf();
  }
  FUN_174e_220a();
  FUN_174e_2277();
  if ((10 < DAT_5057_0120) && (iVar19 = FUN_174e_0573(), iVar19 < 4)) {
    DAT_509f_0046 = 1;
    FUN_174e_262d();
  }
  return (int *)0x0;
}

