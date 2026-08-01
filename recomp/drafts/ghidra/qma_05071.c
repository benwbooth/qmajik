/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_141d_0ea1 at 141d:0ea1
 * Census entries: 0C2D:0EA1
 */


/* WARNING: Control flow encountered bad instruction data */
/* WARNING: Instruction at (ram,0x000106c6) overlaps instruction at (ram,0x000106c4)
    */
/* WARNING: Unable to track spacebase fully for stack */
/* WARNING: Removing unreachable block (ram,0x0001e896) */
/* WARNING: Removing unreachable block (ram,0x0001e8b4) */
/* WARNING: Removing unreachable block (ram,0x0001e8ea) */
/* WARNING: Removing unreachable block (ram,0x0001e902) */
/* WARNING: Removing unreachable block (ram,0x0001e8a9) */
/* WARNING: Removing unreachable block (ram,0x0001e912) */
/* WARNING: Removing unreachable block (ram,0x0001e955) */
/* WARNING: Removing unreachable block (ram,0x0001e98a) */
/* WARNING: Removing unreachable block (ram,0x0001e990) */
/* WARNING: Removing unreachable block (ram,0x0001e9b0) */
/* WARNING: Removing unreachable block (ram,0x0001e9a4) */
/* WARNING: Removing unreachable block (ram,0x0001e9b2) */
/* WARNING: Removing unreachable block (ram,0x0001e9b5) */
/* WARNING: Removing unreachable block (ram,0x0001e9d6) */
/* WARNING: Removing unreachable block (ram,0x0001e9bf) */
/* WARNING: Removing unreachable block (ram,0x0001e9de) */
/* WARNING: Type propagation algorithm not settling */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

char * __cdecl16far FUN_141d_0ea1(int *param_1,int *param_2,int param_3,int param_4)

{
  byte *pbVar1;
  int *piVar2;
  code *pcVar3;
  char *pcVar4;
  long lVar5;
  char cVar6;
  int iVar7;
  int iVar8;
  int iVar9;
  uint *puVar10;
  char *pcVar11;
  char *pcVar12;
  undefined1 uVar14;
  char *pcVar13;
  undefined2 extraout_DX;
  undefined2 extraout_DX_00;
  uint uVar15;
  uint uVar16;
  int *piVar17;
  int *piVar18;
  int iVar19;
  int *piVar20;
  char cVar23;
  char *pcVar21;
  undefined2 *puVar22;
  undefined1 *puVar24;
  undefined1 *puVar25;
  undefined1 *puVar26;
  undefined1 *puVar27;
  undefined1 *puVar28;
  undefined1 *puVar29;
  char *unaff_SI;
  undefined1 *puVar30;
  int *piVar31;
  char *unaff_DI;
  char *pcVar32;
  undefined2 uVar33;
  undefined2 uVar34;
  undefined2 unaff_SS;
  undefined4 uVar35;
  char *pcStack_2e;
  undefined2 uStack_2c;
  char *pcStack_26;
  int *piStack_24;
  uint *local_1e;
  uint local_1c;
  undefined4 local_1a;
  undefined4 local_16;
  int local_10;
  int *local_e;
  int *local_c;
  uint *local_a;
  int *piStack_8;
  ulong local_6;
  
  pcVar21 = param_1._2_2_;
  piVar31 = (int *)param_1;
  local_6 = *(ulong *)((int)DAT_50ac_000e +
                      *(int *)((int)DAT_5057_0108 + (int)(int *)param_1 * 400 +
                               (int)param_1._2_2_ * 8 + 2) * 4);
  pcVar32 = (char *)(local_6 >> 0x10);
  iVar19 = (int)local_6;
  if ((((iVar19 == 0 && pcVar32 == (char *)0x0) ||
       (uVar15 = (int)(int *)param_2 - (int)(int *)param_1 >> 0xf,
       0xc < (int)(((int)(int *)param_2 - (int)(int *)param_1 ^ uVar15) - uVar15))) ||
      (uVar15 = (int)param_2._2_2_ - (int)param_1._2_2_ >> 0xf,
      0xc < (int)(((int)param_2._2_2_ - (int)param_1._2_2_ ^ uVar15) - uVar15))) ||
     ((*(byte *)(iVar19 + 0x30) & 0x80) != 0)) {
    return (char *)0x0;
  }
  local_e = (int *)(uint)((*(byte *)(iVar19 + 0x2d) & 8) != 0);
  iVar7 = FUN_44f9_0005();
  local_c = (int *)(-iVar7 + 100);
  local_1e = (uint *)((int)(int *)param_2 - (int)piVar31);
  local_1c = (int)param_2._2_2_ - (int)pcVar21;
  uVar15 = (int)local_1e >> 0xf;
  iVar8 = ((uint)local_1e ^ uVar15) - uVar15;
  uVar16 = (int)local_1c >> 0xf;
  iVar9 = (local_1c ^ uVar16) - uVar16;
  if ((int)local_1e < 1) {
    puVar10 = (uint *)((char *)s_you_mix_the_potions_together_5f81_061c + 3);
  }
  else {
    puVar10 = (uint *)0x1;
  }
  if ((int)local_1c < 1) {
    pcVar11 = (char *)s_you_mix_the_potions_together_5f81_061c + 3;
  }
  else {
    pcVar11 = (char *)0x1;
  }
  local_16 = (uint *)CONCAT22(pcVar11,puVar10);
  piVar17 = (int *)((int)local_1e * (int)pcVar21 - local_1c * (int)piVar31);
  if (iVar8 == iVar9) {
    local_10 = 1;
  }
  if (iVar8 < iVar9) {
    local_10 = 8;
  }
  if (iVar9 < iVar8) {
    local_10 = 0x10;
  }
  if (((uint)local_1e ^ uVar15) == uVar15) {
    local_10 = 2;
  }
  if ((local_1c ^ uVar16) == uVar16) {
    local_10 = 4;
  }
  local_1a = (uint *)CONCAT22(local_1c,local_1e);
  pcVar13 = pcVar32;
  while( true ) {
    uVar34 = (undefined2)((ulong)DAT_5057_0108 >> 0x10);
    if ((local_1e == (uint *)0x0) && (local_1c == 0)) {
      if (piVar31 != (int *)param_2) {
        return (char *)0x0;
      }
      if (pcVar21 != param_2._2_2_) {
        return (char *)0x0;
      }
      pcVar4 = (char *)*(undefined4 *)
                        ((int)DAT_50ac_000e +
                        *(int *)((int)DAT_5057_0108 + (int)piVar31 * 400 + (int)pcVar21 * 8 + 2) * 4
                        );
      iVar7 = (int)((ulong)pcVar4 >> 0x10);
      pcVar21 = (char *)pcVar4;
      if (pcVar21 == (char *)0x0 && iVar7 == 0) {
        return (char *)0x0;
      }
      iVar8 = FUN_31b3_1c30();
      if (iVar8 < (int)local_c) {
        return (char *)0x0;
      }
      if ((pcVar21[0x2d] & 0x20U) == 0) {
        return pcVar21;
      }
      if ((*(byte *)(iVar19 + 0x2d) & 0x40) == 0) {
        return (char *)0x0;
      }
      return pcVar21;
    }
    pcVar12 = (char *)(local_10 + -1);
    if (pcVar12 < (char *)s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004 + 0xc) break;
    if ((local_e == (int *)0x0) && (iVar8 = FUN_1af5_1cb6(), pcVar13 = pcVar21, iVar8 == 0)) {
      if (piVar31 != (int *)param_2) {
        return (char *)0x0;
      }
      if (pcVar21 != param_2._2_2_) {
        return (char *)0x0;
      }
    }
    local_1e = (uint *)((int)(int *)param_2 - (int)piVar31);
    local_1c = (int)param_2._2_2_ - (int)pcVar21;
  }
  piVar20 = (int *)((int)pcVar12 * 2);
  uVar33 = 0x1000;
  cVar6 = (char)((uint)piVar17 >> 8);
  cVar23 = (char)((uint)piVar20 >> 8);
  switch(pcVar12) {
  case (char *)0x0:
    (&stack0x5055)[(int)piVar31] = (&stack0x5055)[(int)piVar31] + cVar23;
    *(char **)((char *)s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004 + 6) = pcVar12;
    FUN_174e_20cb();
    FUN_174e_21d7();
    FUN_174e_3778();
    FUN_1f48_089e();
    FUN_174e_31f9();
    return (char *)0x0;
  case (char *)0x1:
    if (pcVar13 != (char *)0x1) {
      out(0xb8,(char)pcVar12);
                    /* WARNING: Bad instruction - Truncating control flow here */
      halt_baddata();
    }
    iVar7 = FUN_1f48_05ff();
    piVar31 = (int *)(iVar7 + -1);
    uVar33 = 0x1f48;
    piVar20 = (int *)FUN_1f48_0c1d();
    piVar18 = piVar17;
    if (piVar20 == (int *)0x0 && piVar17 == (int *)0x0) {
      unaff_DI = (char *)s_you_mix_the_potions_together_5f81_061c + 2;
      pcVar21 = (char *)0x0;
      pcVar11 = pcVar32;
    }
    else {
      unaff_SI = (char *)0x0;
      iVar7 = FUN_174e_0573();
      if (iVar7 < 7) {
        FUN_3f51_41f9();
      }
      else {
        FUN_3f51_41f9();
      }
      uVar33 = 0x3f51;
      pcVar21 = pcVar21 + -1;
      if (pcVar21 == (char *)0x0) {
        piVar18 = (int *)((uint)*(byte *)(iVar19 + 0x28) % 3);
        uVar33 = 0x1d01;
        FUN_1d01_172c();
      }
      *local_1a = (uint)*(byte *)(iVar19 + 0x2b);
      *local_16 = (uint)*(byte *)(iVar19 + 0x2c);
      FUN_1f48_06a3();
      if (piVar20 != (int *)0x0 || piVar17 != (int *)0x0) {
        iVar19 = FUN_174e_0573();
        piVar20[0x12] = iVar19 + DAT_5057_011e + 1;
        local_e = piVar20;
        local_c = piVar17;
        goto switchD_1000_51d4_caseD_8;
      }
      unaff_DI = (char *)((int)puVar10 + -1);
    }
    uVar14 = (undefined1)((uint)unaff_SI >> 8);
    if ((char *)0x1ff < pcVar21) goto LAB_1000_0097;
    break;
  case (char *)0x2:
    iVar19 = *(int *)(*(int *)((int)*(undefined4 *)((int)piVar20 + 0x15) + param_3 * 2) * 0x10 +
                     0x14);
    cVar6 = FUN_141d_1753();
    pcVar4 = (char *)(iVar19 + 10);
    *pcVar4 = *pcVar4 + cVar6;
    FUN_1d01_117a();
    pcStack_2e = (char *)0x4;
    piStack_24 = (int *)0x4fe3;
    if ((uRam00000023 & 0x800) != 0) {
      FUN_141d_1753();
      pcStack_2e = (char *)0xa;
      FUN_1d01_117a();
    }
    pcStack_26 = (char *)0x0;
    if ((*(uint *)(pcStack_2e + 0x1f) & 0x400) == 0) {
      s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004._12_2_ =
           s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004._12_2_ | 8;
    }
    if (((int)(int *)param_1 < 4) || (6 < (int)(int *)param_1)) {
      if ((*(uint *)(pcStack_2e + 0x1f) & 0x200) != 0) {
        pcStack_26 = (char *)s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004 + 0x10;
        iVar19 = FUN_174e_0573();
        if (iVar19 < 0xe) {
          s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004._32_2_ =
               s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004._32_2_ | 0x200;
          if (2 < (int)pcVar21) {
            piVar17 = (int *)((int)pcVar21 % 4);
            FUN_174e_0573();
          }
          pcStack_2e = (char *)0x9b;
          FUN_1d01_117a();
          pcStack_26 = (char *)s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004 + 0x10;
          iVar19 = FUN_174e_0573();
          if (iVar19 < 0xb) goto LAB_1d01_1d2d;
        }
      }
      if ((*(uint *)(pcStack_2e + 0x1d) & 0x400) != 0) {
        pcStack_26 = (char *)s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004 + 0x10;
        iVar19 = FUN_174e_0573();
        if (iVar19 < 0xe) {
          s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004._32_2_ =
               s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004._32_2_ | 0x100;
          if (2 < (int)pcVar21) {
            FUN_174e_0573();
            piVar17 = (int *)((int)pcVar21 % 3);
          }
          FUN_1d01_117a();
          if (2 < (int)pcVar21) {
            piVar17 = (int *)((int)pcVar21 % 3);
            FUN_174e_0573();
          }
          pcStack_2e = (char *)0x9a;
          FUN_1d01_117a();
          pcStack_26 = (char *)s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004 + 0x10;
          iVar19 = FUN_174e_0573();
          if (iVar19 < 0xb) goto LAB_1d01_1d2d;
        }
      }
      uStack_2c = 0;
      if (param_4 < 0) {
        pcStack_26 = pcVar21;
        iVar19 = FUN_1d01_12d3();
        if (iVar19 == 0) goto LAB_1d01_1d2d;
        pcStack_26 = (char *)FUN_174e_0573();
        uStack_2c = 0x174e;
        pcStack_2e = (char *)s_lightning_resistant_5ca5_1fe2 + 9;
        param_4 = FUN_1d01_134d();
      }
      uVar34 = (undefined2)((ulong)*(undefined4 *)(pcStack_2e + 0x19) >> 0x10);
      for (local_a = (uint *)((int)*(undefined4 *)(pcStack_2e + 0x19) + param_4 * 2);
          *(uint *)CONCAT22(uVar34,local_a) != 0; local_a = local_a + 1) {
        lVar5 = (ulong)*(uint *)CONCAT22(uVar34,local_a) * 10;
        piVar17 = (int *)((ulong)lVar5 >> 0x10);
        local_1a._0_2_ = (int)lVar5 + 0x676;
        local_1a._2_2_ = (char *)s_broad_sword_50ae_43a2 + 5;
        while ((int)local_1a != 0 || local_1a._2_2_ != (char *)0x0) {
          FUN_31b3_00f9();
          if (*(int *)((int)local_1a + 8) == 0) {
            pcStack_26 = (char *)0x0;
            piVar17 = piStack_24;
            FUN_1d01_1e0b();
            local_1a._0_2_ = 0;
            local_1a._2_2_ = (char *)0x0;
          }
          else {
            pcStack_26 = (char *)0x1;
            FUN_1d01_1e0b();
            lVar5 = (ulong)*(uint *)((int)local_1a + 8) * 10;
            piVar17 = (int *)((ulong)lVar5 >> 0x10);
            local_1a._0_2_ = (int)lVar5 + 0x676;
            local_1a._2_2_ = (char *)s_broad_sword_50ae_43a2 + 5;
          }
        }
      }
    }
LAB_1d01_1d2d:
    if ((*(uint *)(pcStack_26 + 0x10) & 0x200) == 0) {
      if ((*(uint *)(pcStack_26 + 0x10) & 0x100) == 0) {
        return unaff_DI;
      }
      uVar15 = FUN_141d_2648();
      uVar15 = (uint)piVar17 | uVar15;
      if (uVar15 == 0) {
        return unaff_DI;
      }
      iVar19 = FUN_141d_2648();
      local_16._2_2_ = uVar15;
      if (iVar19 != 0 || uVar15 != 0) {
        lVar5 = (ulong)*(uint *)(iVar19 + 0x12) * 0xffff;
        local_16._2_2_ = (uint)((ulong)lVar5 >> 0x10);
        *(undefined2 *)(iVar19 + 0x12) = (int)lVar5;
      }
      local_16._0_2_ = FUN_141d_2648();
    }
    else {
      local_16._2_2_ = FUN_141d_2648();
      local_16._2_2_ = (uint)piVar17 | local_16._2_2_;
      if (local_16._2_2_ == 0) {
        return unaff_DI;
      }
      local_16._0_2_ = FUN_141d_2648();
    }
    if ((int)local_16 != 0 || local_16._2_2_ != 0) {
      *(int *)((int)local_16 + 0x12) = -*(int *)((int)local_16 + 0x12);
    }
    return unaff_DI;
  case (char *)0x3:
    ((char *)((int)piVar20 + (int)pcVar21))[0xff] =
         ((char *)((int)piVar20 + (int)pcVar21))[0xff] + (char)pcVar12;
    piVar18 = (int *)CONCAT11(cVar6 + pcVar21[(int)&param_1 + 2],(char)piVar17);
    unaff_SI = pcVar13;
    pcVar11 = pcVar32;
    break;
  case (char *)0x4:
    iVar19 = ((uint)pcVar12 & 0xff) * (uint)(byte)s_you_are_a_winner____50ae_521a[1];
    iVar19 = CONCAT11((char)((uint)iVar19 >> 8) + cRam00050cfb,(char)iVar19);
    while ((piVar17 != (int *)piStack_8[1] || (iVar19 != *piStack_8))) {
      piStack_8 = (int *)((int)piStack_8 + 0xf);
      uVar15 = (int)local_6 + 1;
      local_6 = (ulong)uVar15;
      if (0x13 < uVar15) {
        s__shift_arrows__move_Map_5057_02a3._11_2_ =
             (int)(char *)s_you_must_have_two_potions__5f81_0601 + 0x14;
        return (char *)s_you_must_have_two_potions__5f81_0601 + 0x14;
      }
switchD_1000_51d4_caseD_f:
      piVar17 = (int *)*(undefined2 *)(-iVar7 + 0x66);
      iVar19 = *(int *)CONCAT22(local_a,local_c);
    }
    iVar19 = (int)local_6 * 0xf;
    FUN_1000_0539();
    *(undefined2 *)(iVar19 + 0x107) = 0;
    *(undefined2 *)(iVar19 + 0x105) = 0;
    uVar35 = FUN_1000_056f();
    *(undefined2 *)(iVar19 + 0x10b) = (int)((ulong)uVar35 >> 0x10);
    *(undefined2 *)(iVar19 + 0x109) = (int)uVar35;
    *(undefined2 *)(iVar19 + 0x10d) = 0;
    return (char *)((int)local_6 + 1);
  case (char *)0x5:
    do {
      pcVar11 = pcVar21;
      piVar2 = piVar31;
      piVar31 = (int *)((int)piVar31 + 1);
      iVar19 = *piVar2;
      *pcVar11 = (char)iVar19;
      pcVar21 = pcVar11 + 1;
    } while ((char)iVar19 != '\0');
    return pcVar11;
  case (char *)0x6:
    iVar19 = CONCAT11(cVar23 + cVar6,(char)piVar20);
    if (pcVar13 == (char *)0x1) {
      *(undefined2 *)(iVar19 + 0x314) = piVar17;
      *(undefined2 *)(iVar19 + 0x312) = pcVar12;
      return (char *)((int)piVar31 + 1);
    }
    return pcVar12;
  case (char *)0x7:
    uVar33 = (undefined2)((ulong)_DAT_5057_0012 >> 0x10);
    puVar22 = (undefined2 *)
              ((int)_DAT_5057_0012 +
              *(int *)((int)DAT_5057_0108 + (int)pcVar21 * 400 + (int)param_1._2_2_ * 8 + 4) * 4);
    puVar22[1] = unaff_DI;
    *puVar22 = 0x4fe3;
    while( true ) {
      uVar34 = (undefined2)((ulong)param_2 >> 0x10);
      piVar31 = (int *)param_2;
      if (*param_2 == 0 && piVar31[1] == 0) break;
      param_2 = *(int **)param_2;
    }
    piVar31[1] = (int)pcVar32;
    *param_2 = iVar19;
    *(undefined2 *)(iVar19 + 6) = uVar34;
    *(undefined2 *)(iVar19 + 4) = piVar31;
    pbVar1 = (byte *)((int)DAT_5057_013b + (int)pcVar21 * 100 + (int)param_1._2_2_ * 2 + 1);
    *pbVar1 = *pbVar1 | 1;
    return (char *)0x0;
  case (char *)0x8:
switchD_1000_51d4_caseD_8:
    FUN_1af5_1f73();
    iVar19 = (int)(int *)DAT_5057_013f;
    local_a = (uint *)local_e;
    piStack_8 = local_c;
    while (*(int *)CONCAT22(piStack_8,local_a) != 0 || local_a[1] != 0) {
      piVar2 = (int *)CONCAT22(piStack_8,local_a);
      local_a = (uint *)*(int **)piVar2;
      piStack_8 = (int *)((ulong)*(int **)piVar2 >> 0x10);
    }
    local_a[1] = (uint)DAT_5057_013f._2_2_;
    *(int *)CONCAT22(piStack_8,local_a) = iVar19;
    if ((int *)DAT_5057_013f != (int *)0x0 || DAT_5057_013f._2_2_ != (int *)0x0) {
      uVar34 = (undefined2)((ulong)*(undefined4 *)CONCAT22(piStack_8,local_a) >> 0x10);
      iVar19 = (int)*(undefined4 *)CONCAT22(piStack_8,local_a);
      *(undefined2 *)(iVar19 + 6) = piStack_8;
      *(undefined2 *)(iVar19 + 4) = local_a;
    }
    DAT_5057_013f._2_2_ = local_c;
    DAT_5057_013f._0_2_ = local_e;
    if ((int)piVar20 + 1 < (int)local_1e) {
      return (char *)((int)piVar20 + 1);
    }
    return (char *)0x0;
  case (char *)0x9:
    pcVar3 = (code *)swi(0x21);
    (*pcVar3)();
    pcVar3 = (code *)swi(0x21);
    piRam000505cf = piVar20;
    pcRam000505d1 = pcVar32;
    (*pcVar3)();
    pcVar3 = (code *)swi(0x21);
    unique0x10000894 = piVar20;
    unique0x10000896 = pcVar32;
    (*pcVar3)();
    pcVar3 = (code *)swi(0x21);
    unique0x10000898 = piVar20;
    unique0x1000089a = pcVar32;
    pcVar21 = (char *)(*pcVar3)();
    return pcVar21;
  case (char *)0xa:
    return pcVar12;
  case (char *)0xb:
    return pcVar12;
  case (char *)0xc:
    if (piVar17 != (int *)0x0 || local_10 + 0x7cebU != (uint)((int)pcVar12 < 0)) {
      FUN_2bbc_1498();
      FUN_1f48_005f();
      FUN_2bbc_14ca();
      FUN_2bbc_14ca();
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b();
    }
    return (char *)0x1;
  case (char *)0xd:
    pcVar21 = (char *)&DAT_4fe3_02db;
    piVar31 = (int *)param_1;
    for (iVar19 = 8; iVar19 != 0; iVar19 = iVar19 + -1) {
      piVar2 = piVar31;
      piVar31 = (int *)((int)piVar31 + 1);
      pcVar4 = pcVar21;
      pcVar21 = pcVar21 + 1;
      *(char *)piVar2 = *pcVar4;
    }
    return (char *)0x4fe3;
  case (char *)0xe:
                    /* WARNING: Bad instruction - Truncating control flow here */
    halt_baddata();
  case (char *)0xf:
    goto switchD_1000_51d4_caseD_f;
  }
  uVar14 = (undefined1)((uint)unaff_SI >> 8);
  pcVar21 = (char *)0x200;
  ((char *)s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004 + 6)[0] = '\0';
  ((char *)s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004 + 6)[1] = '\x02';
LAB_1000_0097:
  uVar34 = CONCAT11(uVar14,4);
  puVar30 = (undefined1 *)(((uint)pcVar21 >> 4) + 1);
  if (&stack0xfffe < puVar30) {
    pcVar21 = (char *)FUN_1000_01aa();
    return pcVar21;
  }
  puRam000505f9 = puVar30 + (int)piVar18;
  iVar19 = (int)puRam000505f9 - iRam000505eb;
  pcVar3 = (code *)swi(0x21);
  puRam000505fd = puRam000505f9;
  (*pcVar3)();
  iVar7 = (int)unaff_DI << ((byte)uVar34 & 0x1f);
  *(undefined2 *)(iVar7 + -2) = uVar33;
  pcVar3 = pcRam00050ca4;
  puVar24 = (undefined1 *)(iVar7 + -4);
  *(undefined2 *)(iVar7 + -4) = 0xc9;
  (*pcVar3)();
  *(undefined2 *)(puVar24 + -2) = 0x1000;
  puVar25 = puVar24 + -4;
  *(undefined2 *)(puVar24 + -4) = 0xce;
  FUN_1000_3da8();
  *(undefined2 *)(puVar25 + -2) = 0x1000;
  *(undefined2 *)(puVar25 + -4) = 0xd3;
  FUN_1000_3ea6();
  pcVar3 = (code *)swi(0x1a);
  (*pcVar3)();
  uRam000505f3 = extraout_DX_00;
  uRam000505f5 = uVar34;
  *(undefined2 *)(puVar25 + -2) = 0x1000;
  pcVar3 = pcRam00050ca8;
  puVar26 = puVar25 + -4;
  *(undefined2 *)(puVar25 + -4) = 0xe4;
  (*pcVar3)();
  *(undefined2 *)(puVar26 + -2) = uRam000505e3;
  *(undefined2 *)(puVar26 + -4) = ram0x000505e1;
  *(undefined2 *)(puVar26 + -6) = ram0x000505df;
  *(undefined2 *)(puVar26 + -8) = ram0x000505dd;
  *(undefined2 *)(puVar26 + -10) = ram0x000505db;
  *(undefined2 *)(puVar26 + -0xc) = 0x1000;
  puVar27 = puVar26 + -0xe;
  *(undefined2 *)(puVar26 + -0xe) = 0xfd;
  uVar34 = FUN_141d_0003();
  *(undefined2 *)(puVar27 + -2) = uVar34;
  *(undefined2 *)(puVar27 + -4) = 0x141d;
  *(undefined2 *)(puVar27 + -6) = 0x103;
  FUN_4c30_0016();
  *(undefined2 *)(puVar27 + -4) = 0x1000;
  *(undefined2 *)(puVar27 + -6) = 0x10d;
  FUN_1000_0168();
  *(undefined2 *)(puVar27 + -4) = 0x1000;
  pcVar3 = pcRam00000736;
  puVar28 = puVar27 + -6;
  *(undefined2 *)(puVar27 + -6) = 0x112;
  (*pcVar3)();
  pcVar3 = (code *)swi(0x21);
  puVar30 = puVar28;
  (*pcVar3)();
  *(undefined2 *)(puVar30 + -2) = 0x1b9;
  FUN_1000_01a2();
  *(undefined2 *)(puVar30 + -2) = 3;
  *(undefined2 *)(puVar30 + -4) = 0x1000;
  puVar29 = puVar30 + -6;
  *(undefined2 *)(puVar30 + -6) = 0x1c2;
  cVar6 = FUN_1000_0103();
  *(char *)(iVar19 + (int)piVar31) = *(char *)(iVar19 + (int)piVar31) + cVar6;
  *(undefined1 **)(puVar29 + -2) = puVar28;
  *(int **)(puVar29 + -4) = piVar31;
  *(int *)(puVar29 + -6) = iVar7;
  uVar15 = *(uint *)(puVar29 + 2);
  pcVar21 = (char *)&DAT_4fe3_040a;
  uRam0000040a = 0;
  do {
    pcVar21 = pcVar21 + -1;
    *pcVar21 = (char)((ulong)uVar15 % 10) + '0';
    uVar15 = uVar15 / 10;
  } while (uVar15 != 0);
  return pcVar21;
}

