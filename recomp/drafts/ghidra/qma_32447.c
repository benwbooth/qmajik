/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3f51_2f37 at 3f51:2f37
 * Census entries: 3761:2F37
 */


/* WARNING: Instruction at (ram,0x0004578a) overlaps instruction at (ram,0x00045789)
    */
/* WARNING: Type propagation algorithm not settling */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int * __cdecl16far FUN_3f51_2f37(uint *param_1,uint *param_2,undefined4 param_3)

{
  uint *puVar1;
  byte *pbVar2;
  int *piVar3;
  char cVar4;
  undefined2 *puVar5;
  undefined4 uVar6;
  undefined4 *puVar7;
  undefined1 uVar8;
  uint uVar9;
  int iVar10;
  uint *puVar11;
  int iVar12;
  int *piVar13;
  int iVar14;
  int *piVar15;
  uint uVar16;
  uint uVar17;
  uint uVar18;
  uint *puVar19;
  uint *puVar20;
  uint uVar21;
  char *pcVar22;
  int iVar23;
  undefined2 uVar24;
  char *pcVar25;
  undefined2 uVar26;
  undefined2 unaff_SS;
  bool bVar27;
  int iVar28;
  int local_2e;
  undefined4 local_1c;
  undefined4 local_18;
  uint *local_12;
  char *local_10;
  uint *local_e;
  char *local_c;
  uint *local_a;
  int local_8;
  undefined4 local_6;
  
  iVar28 = 0x4fe3;
  pcVar22 = (char *)((ulong)param_1 >> 0x10);
  puVar20 = (uint *)param_1;
  iVar10 = FUN_141d_1128(DAT_5057_0143,DAT_5057_0145,*(undefined1 *)((int)puVar20 + 0xd),
                         (char)puVar20[7]);
  if (iVar10 != 0) {
    FUN_4625_1249(10);
  }
  if ((uint *)param_2 != (uint *)0x0 || param_2._2_2_ != (char *)0x0) {
    if (((uint *)param_2)[9] == 0) {
      FUN_1af5_1e4d(*(undefined1 *)((int)puVar20 + 0xd),(char)puVar20[7],puVar20,pcVar22);
      goto LAB_3f51_3464;
    }
    local_2e = (int)((uint *)param_2)[9] / 10;
  }
  iVar23 = (int)((ulong)*(undefined4 *)param_2 >> 0x10);
  iVar10 = (int)*(undefined4 *)param_2;
  if (iVar10 != 0 || iVar23 != 0) {
    local_1c = (ulong)(uint)(*(int *)(iVar10 + 0x12) >> 8) << 0x10;
    local_18 = CONCAT22(local_18._2_2_,*(undefined2 *)(iVar10 + 0x12)) & 0xffff00ff;
  }
  uVar6 = *(undefined4 *)((uint)*(byte *)((int)puVar20 + 0x13) * 4 + 0x4187);
  uVar8 = *(undefined1 *)((int)uVar6 + (uint)(byte)puVar20[9] * 0xb);
  uVar21 = (uint)*(byte *)((int)puVar20 + 0xd);
  uVar9 = (uint)(byte)puVar20[7];
  local_e = (uint *)(local_1c._2_2_ - uVar21);
  local_c = (char *)((uint)local_18 - uVar9);
  uVar17 = (int)local_e >> 0xf;
  iVar10 = ((uint)local_e ^ uVar17) - uVar17;
  uVar18 = (int)local_c >> 0xf;
  iVar23 = ((uint)local_c ^ uVar18) - uVar18;
  if ((int)local_e < 1) {
    puVar11 = (uint *)((char *)s_you_mix_the_potions_together_5f81_061c + 3);
  }
  else {
    puVar11 = (uint *)0x1;
  }
  if ((int)local_c < 1) {
    iVar12 = -1;
  }
  else {
    iVar12 = 1;
  }
  puVar19 = (uint *)((int)local_e * uVar9 - (int)local_c * uVar21);
  local_6 = (uint *)CONCAT22(local_6._2_2_,puVar19);
  if (iVar10 == iVar23) {
    local_6 = (uint *)CONCAT22(1,puVar19);
  }
  if (iVar10 < iVar23) {
    local_6 = (uint *)CONCAT22(8,(uint *)local_6);
  }
  if (iVar23 < iVar10) {
    local_6 = (uint *)CONCAT22(0x10,(uint *)local_6);
  }
  if (((uint)local_e ^ uVar17) == uVar17) {
    local_6 = (uint *)CONCAT22(2,(uint *)local_6);
  }
  pcVar25 = pcVar22;
  local_10 = local_c;
  local_12 = local_e;
  if (((uint)local_c ^ uVar18) == uVar18) {
    local_6 = (uint *)CONCAT22(4,(uint *)local_6);
  }
LAB_3f51_3437:
  if ((local_12 == (uint *)0x0) && (local_10 == (char *)0x0)) goto LAB_3f51_3449;
  local_1c = CONCAT22(local_1c._2_2_,uVar9);
  piVar13 = (int *)((int)local_6._2_2_ + -1);
  uVar17 = uVar21;
  uVar18 = uVar9;
  if ((char *)s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004 + 0xb < piVar13) goto LAB_3f51_3151;
  local_a = (uint *)((int)piVar13 * 2);
  switch(piVar13) {
  case (int *)0x0:
    puVar1 = (uint *)*(undefined4 *)((int)(undefined2 *)&DAT_4fe3_0107 + 1);
    pcVar25 = (char *)((ulong)puVar1 >> 0x10);
    local_a = (uint *)puVar1;
    break;
  case (int *)0x1:
    if (((local_a[1] != local_18._2_2_) || (*local_a != (uint)local_18)) &&
       (uVar6 = *(undefined4 *)((int)*(undefined4 *)(puVar20 + 0xe) + 4),
       uVar24 = (undefined2)((ulong)uVar6 >> 0x10), iVar10 = (int)uVar6,
       iVar10 = FUN_141d_3151(*(undefined2 *)(iVar10 + 0x14),*(undefined2 *)(iVar10 + 0x16),0x3eb,
                              puVar20,pcVar22), iVar10 != 0)) {
      return (int *)0x0;
    }
    puVar1 = *(uint **)(puVar20 + 0xe);
    uVar17 = ((uint *)puVar1)[1];
    if ((uVar17 != local_18._2_2_) || (*puVar1 != (uint)local_18)) {
      uVar24 = (undefined2)((ulong)*(undefined4 *)(puVar20 + 0xe) >> 0x10);
      iVar10 = (int)*(undefined4 *)(puVar20 + 0xe);
      uVar17 = *(uint *)(iVar10 + 6);
      if ((uVar17 != local_18._2_2_) || (*(uint *)(iVar10 + 4) != (uint)local_18)) {
        local_c = (char *)0x1;
      }
    }
    if (uVar9 == 0) {
      if (local_c == (char *)0x0) {
        puVar1 = *(uint **)(puVar20 + 0xe);
        if ((((uint *)puVar1)[1] == local_18._2_2_) && (*puVar1 == (uint)local_18)) {
          puVar5 = *(undefined2 **)(puVar20 + 0xe);
          ((undefined2 *)puVar5)[1] = 0;
          *puVar5 = 0;
        }
        uVar24 = (undefined2)((ulong)*(undefined4 *)(puVar20 + 0xe) >> 0x10);
        iVar10 = (int)*(undefined4 *)(puVar20 + 0xe);
        if ((*(uint *)(iVar10 + 6) == local_18._2_2_) && (*(uint *)(iVar10 + 4) == (uint)local_18))
        {
          uVar24 = (undefined2)((ulong)*(undefined4 *)(puVar20 + 0xe) >> 0x10);
          iVar10 = (int)*(undefined4 *)(puVar20 + 0xe);
          *(undefined2 *)(iVar10 + 6) = 0;
          *(undefined2 *)(iVar10 + 4) = 0;
        }
      }
      else {
        FUN_227b_3327(puVar20,pcVar22,(uint)local_18,local_18._2_2_);
      }
    }
    else {
      iVar10 = FUN_227b_3d86((uint)local_18,local_18._2_2_);
      uVar18 = uVar17;
      iVar28 = FUN_141d_2648(*(undefined2 *)((uint)local_18 + 0x14),
                             *(undefined2 *)((uint)local_18 + 0x16),10);
      *(uint *)(iVar28 + 0x12) = uVar9;
      iVar28 = FUN_141d_2648(*(undefined2 *)(iVar10 + 0x14),*(undefined2 *)(iVar10 + 0x16),10);
      *(uint *)(iVar28 + 0x12) = uVar21;
      local_18 = CONCAT22(uVar17,iVar10);
    }
    iVar10 = FUN_227b_3935((uint *)param_2,param_2._2_2_,(uint)local_18,local_18._2_2_);
    if (iVar10 == 0) {
      if ((DAT_5057_0145 == param_2._2_2_) && (DAT_5057_0143 == (uint *)param_2)) {
        pcVar22 = DAT_5057_0145;
        uVar24 = FUN_1d01_05e5((uint)local_18,local_18._2_2_);
        FUN_4f4a_0043(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x25d,0x60d9,uVar24
                      ,pcVar22);
      }
      else if ((DAT_5057_0145 == pcVar22) && (DAT_5057_0143 == puVar20)) {
        pcVar22 = DAT_5057_0145;
        uVar24 = FUN_1d01_05e5((uint)local_18,local_18._2_2_);
        FUN_4f4a_0043(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x26a,0x60d9,uVar24
                      ,pcVar22);
      }
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
    }
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(0x24c,0x60d9);
  case (int *)0x2:
    puVar1 = (uint *)((int)local_a + uVar9 + 0x31);
    *puVar1 = *puVar1 ^ (uint)puVar19;
    uRam00065ec1 = uRam00065ec1 ^ (uint)local_a;
    puVar1 = (uint *)((int)local_a + uVar9 + 0x31);
    *puVar1 = *puVar1 ^ (uint)puVar19;
    puVar1 = (uint *)((int)local_a + uVar9 + 0x31);
    *puVar1 = *puVar1 ^ (uint)puVar19;
    puVar1 = (uint *)((int)local_a + uVar9 + 0x31);
    *puVar1 = *puVar1 ^ (uint)puVar19;
    puVar1 = (uint *)((int)local_a + uVar21 + 0x31);
    *puVar1 = *puVar1 ^ (uint)piVar13;
    uVar17 = uVar21 + (int)puVar11;
    goto code_r0x00042624;
  case (int *)0x3:
    *(byte *)((int)local_a + uVar9) = *(byte *)((int)local_a + uVar9) | (byte)piVar13;
    break;
  case (int *)0x4:
    FUN_2bbc_1498(piVar13);
    uVar24 = FUN_1d01_05e5(puVar20,pcVar22);
    FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uVar24,puVar19);
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
  case (int *)0x5:
    if ((local_a == (uint *)0x0 && iVar12 == 0) || ((*(byte *)((int)local_a + 0x2d) & 0x80) != 0)) {
      return (int *)0x1;
    }
    uVar21 = ((uint *)param_2)[4] & 0x7fff;
    uVar9 = ((uint *)param_2)[9];
    if ((*(uint *)(uVar21 * 0x21 + 9) & 0x40) != 0) {
      uVar9 = (int)uVar9 / 10 + 1;
    }
    if ((*(uint *)(uVar21 * 0x21 + 9) & 0x20) != 0) {
      uVar9 = uVar9 << 2;
    }
    if ((*(uint *)(uVar21 * 0x21 + 9) & 0x80) != 0) {
      uVar9 = -uVar9;
    }
    puVar7 = DAT_5057_013f;
    if ((*(uint *)(uVar21 * 0x21 + 9) & 0x200) != 0) {
      while( true ) {
        local_6._0_2_ = (uint *)puVar7;
        local_6._2_2_ = (char *)((ulong)puVar7 >> 0x10);
        if ((uint *)local_6 == (uint *)0x0 && local_6._2_2_ == (char *)0x0) break;
        pbVar2 = (byte *)((int)DAT_5057_013b + (uint)*(byte *)((int)(uint *)local_6 + 0x2b) * 100 +
                          (uint)*(byte *)((int)(uint *)local_6 + 0x2c) * 2 + 1);
        *pbVar2 = *pbVar2 | 1;
        puVar7 = (undefined4 *)*puVar7;
      }
    }
    if ((*(uint *)(uVar21 * 0x21 + 9) & 0x400) != 0) {
      FUN_141d_29e4();
    }
    local_c = (char *)((ulong)uVar21 * 0x21 >> 0x10);
    local_e = (uint *)FUN_141d_2648(local_a[4],local_a[5],
                                    *(undefined2 *)((int)((ulong)uVar21 * 0x21) + 0x15));
    while( true ) {
      if (local_e == (uint *)0x0 && local_c == (char *)0x0) {
        return (int *)0x0;
      }
      if ((*(uint *)(uVar21 * 0x21 + 9) & 2) != 0) break;
      if (local_e[9] == uVar9) goto LAB_3f51_0f33;
      pcVar22 = (char *)((ulong)uVar21 * 0x21 >> 0x10);
      local_e = (uint *)FUN_141d_2648(*(uint *)CONCAT22(local_c,local_e),local_e[1],
                                      *(undefined2 *)((int)((ulong)uVar21 * 0x21) + 0x15));
      local_c = pcVar22;
    }
    local_e[9] = local_e[9] - uVar9;
    if (local_e[9] != 0) {
      if ((DAT_5057_0145 == (char *)iVar12) && (DAT_5057_0143 == local_a)) {
        FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x13f,0x60d9);
        FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,
                      *(undefined2 *)(uVar21 * 0x21 + 0x1b),*(undefined2 *)(uVar21 * 0x21 + 0x1d));
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
      }
      goto LAB_3f51_0f9b;
    }
    goto LAB_3f51_0f4c;
  case (int *)0x6:
    FUN_141d_3151(local_a[10],local_a[0xb]);
    if ((uint *)local_6 != (uint *)0x0 || local_6._2_2_ != (char *)0x0) {
      FUN_141d_3151(puVar11[10],puVar11[0xb],0x3f1,(uint *)local_6,local_6._2_2_);
    }
    return (int *)0x1;
  default:
    return piVar13;
  case (int *)0x8:
    goto switchD_4000_25fc_caseD_8;
  case (int *)0xa:
    uVar9 = local_a[2];
    puVar20 = local_a;
    local_a = puVar11;
    goto code_r0x0004044a;
  case (int *)0xb:
    in(puVar19);
    uVar24 = 0x60d9;
    puVar11 = (uint *)*param_1;
    *param_1 = *param_1 - (int)(uint *)param_2;
    puVar20[1] = (puVar20[1] - (int)param_2._2_2_) - (uint)(puVar11 < (uint *)param_2);
    pcVar25 = pcVar22;
    piVar15 = (int *)FUN_1000_3eea(0x60d9);
    local_6 = (uint *)CONCAT22(pcVar25,piVar15);
    bVar27 = param_2._2_2_ +
             ((char *)s_you_mix_the_potions_together_5f81_061c + 2 < (uint *)param_2) == (char *)0x0
    ;
    piVar15[1] = (int)(param_2._2_2_ +
                      ((char *)s_you_mix_the_potions_together_5f81_061c + 2 < (uint *)param_2));
    *local_6 = (int)(uint *)param_2 + 1;
    piVar15[3] = (int)pcVar22;
    piVar15[2] = (int)puVar20;
    FUN_1000_3f45();
    piVar13 = piVar15;
    if (!bVar27) {
      pcVar22 = pcVar25;
      iVar10 = FUN_1000_3eea(uVar24);
      *(undefined2 *)(iVar10 + 6) = pcVar25;
      *(int *)(iVar10 + 4) = (int)piVar15;
      piVar13 = DAT_6308_0002;
      pcVar25 = DAT_6308_0004;
    }
    DAT_6308_0004 = pcVar25;
    DAT_6308_0002 = piVar13;
    return piVar15 + 4;
  case (int *)0xc:
    while( true ) {
      piVar13 = (int *)((int)piVar13 + 1);
      puVar1 = (uint *)(&stack0xfffe + uVar9);
      *puVar1 = *puVar1 ^ (uint)piVar13;
      if (*puVar1 != 0) break;
LAB_3f51_310c:
      puVar1 = (uint *)((int)local_a + uVar9 + 0x31);
      *puVar1 = *puVar1 ^ (uint)puVar19;
    }
code_r0x00042624:
    uVar18 = uVar9 + iVar12;
LAB_3f51_3151:
    iVar10 = FUN_1af5_1b6a(uVar17,uVar18);
    if (iVar10 == 0) {
      uVar24 = (undefined2)((ulong)DAT_50ac_000e >> 0x10);
      piVar13 = (int *)((int)DAT_50ac_000e +
                       *(int *)((int)DAT_5057_0108 + uVar17 * 400 + uVar18 * 8 + 2) * 4);
      iVar10 = piVar13[1];
      iVar28 = *piVar13;
      if ((iVar10 == 0 && iVar28 == 0) ||
         (iVar23 = FUN_44f9_0039(iVar28,iVar10,puVar20,pcVar22,0), iVar23 == 0)) {
        uVar24 = (undefined2)((ulong)DAT_50ac_000a >> 0x10);
        piVar13 = (int *)((int)DAT_50ac_000a +
                         *(int *)((int)DAT_5057_0108 + uVar17 * 400 + uVar18 * 8) * 4);
        iVar10 = piVar13[1];
        iVar28 = *piVar13;
        if ((iVar10 == 0 && iVar28 == 0) || (*(byte *)(iVar28 + 0xb) < 0x32)) {
          FUN_1af5_1e4d(uVar21,uVar9,puVar20,pcVar22);
        }
        else {
          FUN_2721_4151(puVar20,pcVar22,iVar28,iVar10);
        }
      }
      else {
        FUN_2721_3cd2(iVar28,iVar10,puVar20,pcVar22);
      }
      goto LAB_3f51_3459;
    }
    if (puVar20 == (uint *)0x0 && pcVar22 == (char *)0x0) {
      return (int *)0x0;
    }
    if (puVar20[8] == 0x80) {
      return (int *)0x0;
    }
    iVar10 = FUN_141d_1a33(uVar17,uVar18);
    pcVar25 = pcVar22;
    if (iVar10 != 0) {
      iVar10 = FUN_141d_1128(DAT_5057_0143,DAT_5057_0145,uVar17,uVar18);
      pcVar25 = (char *)s_broad_sword_50ae_43a2 + 5;
      if (iVar10 != 0) {
        FUN_1000_11c6(((uVar17 - DAT_5057_0114) + 1) * DAT_6194_098b,
                      ((uVar18 - DAT_5057_0116) + 1) * DAT_6194_09a3);
        DAT_5057_0060 = uVar8;
        FUN_4625_0d4c(DAT_6194_0999,0x60,(char *)s_broad_sword_50ae_43a2 + 5);
        cVar4 = *(char *)((int)DAT_5057_013b + uVar17 * 100 + uVar18 * 2);
        local_18 = local_18 & 0xffff;
        while ((int)local_18._2_2_ < DAT_6194_0012) {
          local_18 = CONCAT22(local_18._2_2_ + 1,(uint)local_18);
        }
        FUN_1000_11c6(((uVar17 - DAT_5057_0114) + 1) * DAT_6194_098b,
                      ((uVar18 - DAT_5057_0116) + 1) * DAT_6194_09a3);
        DAT_5057_0060 = cVar4;
        FUN_1000_16bc(((uVar17 - DAT_5057_0114) + 1) * DAT_6194_098b,
                      ((uVar18 - DAT_5057_0116) + 1) * DAT_6194_09a3,DAT_5057_0110,DAT_5057_0112,0);
        *(char *)((int)DAT_5057_013b + uVar17 * 100 + uVar18 * 2) = DAT_5057_0060;
        if (DAT_5057_0060 != ' ') {
          FUN_4625_0d4c(0,0x60,(char *)s_broad_sword_50ae_43a2 + 5);
        }
        puVar19 = (uint *)((char *)s_broad_sword_50ae_43a2 + 5);
        pcVar25 = (char *)((ulong)DAT_5057_013b >> 0x10);
        pbVar2 = (byte *)((int)DAT_5057_013b + uVar17 * 100 + uVar18 * 2 + 1);
        *pbVar2 = *pbVar2 | 1;
      }
    }
    uVar21 = uVar17;
    uVar9 = uVar18;
    if (0 < local_2e) goto code_r0x00042937;
    goto LAB_3f51_3449;
  case (int *)0xd:
    do {
      puVar7 = *(undefined4 **)local_a;
      while( true ) {
        local_a = (uint *)puVar7;
        local_8 = (int)((ulong)puVar7 >> 0x10);
        if (local_a == (uint *)0x0 && local_8 == 0) break;
        while (puVar11 = (uint *)FUN_437f_0c94(puVar20,pcVar22,local_a,local_8),
              puVar11 != (uint *)0x0 || puVar19 != (uint *)0x0) {
          if (*param_2 != 0 || ((uint *)param_2)[1] != 0) {
            uVar21 = *param_2;
            puVar11[1] = ((uint *)param_2)[1];
            *(uint *)CONCAT22(puVar19,puVar11) = uVar21;
            uVar6 = *(undefined4 *)CONCAT22(puVar19,puVar11);
            uVar24 = (undefined2)((ulong)uVar6 >> 0x10);
            iVar10 = (int)uVar6;
            *(undefined2 *)(iVar10 + 6) = puVar19;
            *(undefined2 *)(iVar10 + 4) = puVar11;
          }
          ((uint *)param_2)[1] = (uint)puVar19;
          *param_2 = (uint)puVar11;
        }
        puVar7 = (undefined4 *)*puVar7;
      }
      local_a = (uint *)local_6 + 2;
      local_6 = (uint *)CONCAT22(local_6._2_2_,local_a);
      iVar28 = iVar28 + 1;
      pcVar25 = local_6._2_2_;
    } while (iVar28 < 0x10);
    puVar7 = (undefined4 *)*(undefined4 *)((int)param_3 + 0x18);
    while( true ) {
      local_a = (uint *)puVar7;
      local_8 = (int)((ulong)puVar7 >> 0x10);
      if (local_a == (uint *)0x0 && local_8 == 0) break;
      while (puVar11 = (uint *)FUN_437f_0c94(puVar20,pcVar22,local_a,local_8),
            puVar11 != (uint *)0x0 || puVar19 != (uint *)0x0) {
        if (*param_2 != 0 || ((uint *)param_2)[1] != 0) {
          uVar21 = *param_2;
          puVar11[1] = ((uint *)param_2)[1];
          *(uint *)CONCAT22(puVar19,puVar11) = uVar21;
          uVar6 = *(undefined4 *)CONCAT22(puVar19,puVar11);
          uVar24 = (undefined2)((ulong)uVar6 >> 0x10);
          iVar10 = (int)uVar6;
          *(undefined2 *)(iVar10 + 6) = puVar19;
          *(undefined2 *)(iVar10 + 4) = puVar11;
        }
        ((uint *)param_2)[1] = (uint)puVar19;
        *param_2 = (uint)puVar11;
      }
      puVar7 = (undefined4 *)*puVar7;
    }
    return (int *)0x0;
  case (int *)0xe:
    *(uint *)((int)local_a + uVar9) = *(uint *)((int)local_a + uVar9) ^ (uint)local_a;
    puVar1 = (uint *)((int)local_a + uVar9 + 0x31);
    *puVar1 = *puVar1 ^ (uint)puVar19;
    puVar1 = (uint *)((int)local_a + uVar9 + 0x31);
    *puVar1 = *puVar1 ^ (uint)puVar19;
    puVar1 = (uint *)((int)local_a + uVar9 + 0x31);
    *puVar1 = *puVar1 ^ (uint)puVar19;
    puVar1 = (uint *)((int)local_a + uVar9 + 0x31);
    *puVar1 = *puVar1 ^ (uint)puVar19;
    puVar1 = (uint *)((int)local_a + uVar9 + 0x31);
    *puVar1 = *puVar1 ^ (uint)puVar19;
    goto LAB_3f51_310c;
  case (int *)0xf:
    iVar10 = FUN_141d_2648(local_a[10],local_a[0xb]);
    if (puVar19 != (uint *)0x0 || iVar10 != 0) {
      FUN_4625_1249(0x13);
      if ((DAT_5057_0145 == pcVar22) && (DAT_5057_0143 == puVar20)) {
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b(0x278,0x60d9);
      }
      *(char *)((uint)local_18 + 10) = *(char *)((uint)local_18 + 10) + -1;
      if (*(char *)((uint)local_18 + 10) == '\0') {
        piVar3 = *(int **)(puVar20 + 0xe);
        uVar24 = (undefined2)((ulong)*(undefined4 *)(puVar20 + 0xe) >> 0x10);
        iVar10 = (int)*(undefined4 *)(puVar20 + 0xe);
        if ((((int *)piVar3)[1] == *(int *)(iVar10 + 6)) && (*piVar3 == *(int *)(iVar10 + 4))) {
          uVar24 = (undefined2)((ulong)*(undefined4 *)(puVar20 + 0xe) >> 0x10);
          iVar10 = (int)*(undefined4 *)(puVar20 + 0xe);
          *(undefined2 *)(iVar10 + 6) = 0;
          *(undefined2 *)(iVar10 + 4) = 0;
        }
        puVar5 = *(undefined2 **)(puVar20 + 0xe);
        ((undefined2 *)puVar5)[1] = 0;
        *puVar5 = 0;
        if ((DAT_5057_0145 == pcVar22) && (DAT_5057_0143 == puVar20)) {
                    /* WARNING: Subroutine does not return */
          FUN_174e_030b(0x297,0x60d9);
        }
        *(undefined1 *)((uint)local_18 + 0xd) = 0;
        *(undefined1 *)((uint)local_18 + 0xe) = 0;
        FUN_3bd6_000b((uint)local_18,local_18._2_2_,0);
      }
    }
    uVar6 = *(undefined4 *)((uint)*(byte *)((uint)local_18 + 0x13) * 4 + 0x4187);
    uVar6 = *(undefined4 *)((int)uVar6 + (uint)*(byte *)((uint)local_18 + 0x12) * 0xb + 5);
    local_1c._2_2_ = (int)((ulong)uVar6 >> 0x10);
    iVar10 = 0;
    iVar28 = (int)uVar6 + (uint)*(byte *)((uint)local_18 + 0xf) * 0x21;
    if ((*(uint *)(iVar28 + 0x1f) & 0x100) != 0) {
      iVar28 = FUN_141d_1753(*(undefined2 *)(iVar28 + 0xe),*(undefined2 *)(iVar28 + 10),
                             *(undefined2 *)(iVar28 + 0xc));
      uVar21 = uVar21 + iVar28;
      local_6 = (uint *)CONCAT22(1,(uint *)local_6);
    }
    FUN_141d_3151(*(undefined2 *)((uint)local_18 + 0x14),*(undefined2 *)((uint)local_18 + 0x16),
                  0x402,(uint *)param_2,param_2._2_2_);
    if ((*(byte *)((int)(uint *)param_2 + 0x2d) & 0x80) != 0) {
      return (int *)0x1;
    }
    iVar28 = FUN_1d01_2316((uint *)param_2,param_2._2_2_,(uint)local_18,local_18._2_2_,uVar21);
    if ((*(byte *)((int)(uint *)param_2 + 0x2d) & 0x80) != 0) {
      return (int *)0x1;
    }
    cVar4 = (char)puVar20[0x13];
    if (((local_6._2_2_ == (char *)0x0) ||
        (((*(char *)((int)puVar20 + 0x27) == '\0' && (0x12 < iVar12)) &&
         (((cVar4 == '\x01' ||
           (((((cVar4 == '\x15' || (cVar4 == '\x04')) || (cVar4 == '\x05')) ||
             ((cVar4 == '\x03' || (cVar4 == '\r')))) || (cVar4 == '\x0f')))) || (cVar4 == '\x06'))))
        )) && (uVar24 = (undefined2)((ulong)*(undefined4 *)(puVar20 + 0xe) >> 0x10),
              iVar23 = (int)*(undefined4 *)(puVar20 + 0xe),
              *(int *)(iVar23 + 4) != 0 || *(int *)(iVar23 + 6) != 0)) {
      uVar24 = (undefined2)((ulong)*(undefined4 *)(puVar20 + 0xe) >> 0x10);
      iVar23 = (int)*(undefined4 *)(puVar20 + 0xe);
      iVar10 = *(int *)(iVar23 + 6);
      piVar3 = *(int **)(puVar20 + 0xe);
      if ((iVar10 != ((int *)piVar3)[1]) || (*(int *)(iVar23 + 4) != *piVar3)) {
        uVar6 = *(undefined4 *)((int)*(undefined4 *)(puVar20 + 0xe) + 4);
        uVar24 = (undefined2)((ulong)uVar6 >> 0x10);
        iVar12 = (int)uVar6;
        iVar23 = FUN_141d_2648(*(undefined2 *)(iVar12 + 0x14),*(undefined2 *)(iVar12 + 0x16),0x4c);
        if (iVar10 != 0 || iVar23 != 0) {
          FUN_4625_1249(0x13);
          if ((DAT_5057_0145 == pcVar22) && (DAT_5057_0143 == puVar20)) {
                    /* WARNING: Subroutine does not return */
            FUN_174e_030b(0x278,0x60d9);
          }
          *(char *)(iVar12 + 10) = *(char *)(iVar12 + 10) + -1;
          if (*(char *)(iVar12 + 10) == '\0') {
            uVar26 = (undefined2)((ulong)*(undefined4 *)(puVar20 + 0xe) >> 0x10);
            iVar10 = (int)*(undefined4 *)(puVar20 + 0xe);
            *(undefined2 *)(iVar10 + 6) = 0;
            *(undefined2 *)(iVar10 + 4) = 0;
            if ((DAT_5057_0145 == pcVar22) && (DAT_5057_0143 == puVar20)) {
                    /* WARNING: Subroutine does not return */
              FUN_174e_030b(0x297,0x60d9);
            }
            *(undefined1 *)(iVar12 + 0xd) = 0;
            *(undefined1 *)(iVar12 + 0xe) = 0;
            FUN_3bd6_000b(iVar12,uVar24,0);
          }
        }
        uVar6 = *(undefined4 *)((uint)*(byte *)(iVar12 + 0x13) * 4 + 0x4187);
        uVar6 = *(undefined4 *)((int)uVar6 + (uint)*(byte *)(iVar12 + 0x12) * 0xb + 5);
        local_1c._2_2_ = (int)((ulong)uVar6 >> 0x10);
        iVar10 = 0;
        iVar23 = (int)uVar6 + (uint)*(byte *)(iVar12 + 0xf) * 0x21;
        if ((*(uint *)(iVar23 + 0x1f) & 0x100) != 0) {
          if (local_6._2_2_ != (char *)0x0) {
            iVar14 = FUN_44f9_00dd(puVar20,pcVar22,(uint *)param_2,param_2._2_2_);
            if (iVar14 == 0) goto LAB_437f_135e;
            FUN_4625_1249(1);
          }
          iVar23 = FUN_141d_1753(*(undefined2 *)(iVar23 + 0xe),*(undefined2 *)(iVar23 + 10),
                                 *(undefined2 *)(iVar23 + 0xc));
          FUN_141d_3151(*(undefined2 *)(iVar12 + 0x14),*(undefined2 *)(iVar12 + 0x16),0x402,
                        (uint *)param_2,param_2._2_2_);
          if ((*(byte *)((int)(uint *)param_2 + 0x2d) & 0x80) != 0) {
            return (int *)0x1;
          }
          iVar28 = FUN_1d01_2316((uint *)param_2,param_2._2_2_,iVar12,uVar24,iVar28 + iVar23);
          if ((*(byte *)((int)(uint *)param_2 + 0x2d) & 0x80) != 0) {
            return (int *)0x1;
          }
        }
      }
    }
LAB_437f_135e:
    iVar23 = FUN_141d_2693(((uint *)param_2)[4],((uint *)param_2)[5],0x405);
    if (iVar23 != 0 || iVar10 != 0) {
      puVar5 = (undefined2 *)(*(int *)(iVar23 + 10) * 4 + 0x16d1);
      (*(code *)*puVar5)(0x141d,(uint *)param_2,param_2._2_2_,iVar23,iVar10);
    }
    iVar28 = FUN_2721_419a((uint *)param_2,param_2._2_2_,iVar28);
    iVar10 = FUN_3bd6_2296((uint *)param_2,param_2._2_2_,0x40a,
                           *(undefined1 *)((int)*(undefined4 *)((uint *)param_2 + 10) + 0x1b));
    iVar10 = uVar9 + iVar10;
    if (0x5a < iVar10) {
      iVar10 = 0x5a;
    }
    iVar28 = iVar28 - (iVar28 * iVar10) / 100;
    if (iVar28 < 0) {
      iVar28 = 0;
    }
    piVar3 = (int *)((int)*(undefined4 *)((uint *)param_2 + 10) + 0x10);
    *piVar3 = *piVar3 - iVar28;
    iVar10 = *(int *)((int)*(undefined4 *)((uint *)param_2 + 10) + 0x10);
    if ((DAT_5057_0145 == pcVar22) && (DAT_5057_0143 == puVar20)) {
      FUN_4f4a_0043(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x2ac,0x60d9,iVar28);
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
    }
    if (iVar10 < 1) {
      local_a = (uint *)0x0;
    }
    else {
      local_a = (uint *)(*(int *)((int)*(undefined4 *)((uint *)param_2 + 10) + 0xe) / iVar10);
    }
    if ((local_a == (uint *)0x0) || (1 < (int)local_a)) {
      if ((DAT_5057_0145 == param_2._2_2_) && (DAT_5057_0143 == (uint *)param_2)) {
        FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x2dd,0x60d9);
      }
      else {
        pcVar22 = DAT_5057_0145;
        FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x2cc,0x60d9);
        uVar24 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
        iVar10 = FUN_141d_0ea1(*(undefined1 *)((int)(uint *)_DAT_5057_0143 + 0x2b),
                               (char)((uint *)_DAT_5057_0143)[0x16],
                               *(undefined1 *)((int)(uint *)param_2 + 0x2b),
                               (char)((uint *)param_2)[0x16]);
        if (iVar10 == 0) {
          FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x2d1,0x60d9);
        }
        else {
          uVar24 = FUN_1f48_005f((uint *)param_2,param_2._2_2_);
          FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uVar24,pcVar22);
        }
        FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x2d9,0x60d9);
      }
      if ((int)local_a < 5) {
        FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,
                      *(undefined2 *)((int)local_a * 4 + 6),*(undefined2 *)((int)local_a * 4 + 8));
      }
      else {
        FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uRam00060daa,
                      uRam00060dac);
      }
      if (((DAT_5057_0145 == param_2._2_2_) && (DAT_5057_0143 == (uint *)param_2)) ||
         (iVar10 = FUN_141d_0ea1(*(undefined1 *)((int)DAT_5057_0143 + 0x2b),
                                 (char)DAT_5057_0143[0x16],
                                 *(undefined1 *)((int)(uint *)param_2 + 0x2b),
                                 (char)((uint *)param_2)[0x16]), iVar10 != 0)) {
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
      }
    }
    pcVar22 = DAT_5057_0145;
    if ((DAT_5057_0145 == param_2._2_2_) && (DAT_5057_0143 == (uint *)param_2)) {
      FUN_2de8_0059((uint *)param_2,param_2._2_2_);
    }
    else if ((((uint *)param_2)[6] == 0 && ((uint *)param_2)[7] == 0) &&
            (iVar10 = FUN_174e_0573(0x14), iVar10 < 3)) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x2e5,0x60d9);
    }
    if (*(int *)((int)*(undefined4 *)((uint *)param_2 + 10) + 0x10) < 0) {
      FUN_1f48_1a4b((uint *)param_2,param_2._2_2_);
    }
    if ((*(byte *)((int)(uint *)param_2 + 0x2d) & 0x80) == 0) {
      iVar10 = FUN_141d_2648(((uint *)param_2)[4],((uint *)param_2)[5],0x1a);
      if (pcVar22 != (char *)0x0 || iVar10 != 0) {
        FUN_141d_2a22((uint *)param_2,param_2._2_2_,iVar10,pcVar22);
      }
      if (((DAT_5057_0145 == param_2._2_2_) && (DAT_5057_0143 == (uint *)param_2)) ||
         (((uint *)param_2)[6] != 0 || ((uint *)param_2)[7] != 0)) {
        if ((*(byte *)((int)(uint *)param_2 + 0x2d) & 1) != 0) {
          return (int *)0x1;
        }
        iVar10 = FUN_141d_0ea1(*(undefined1 *)((int)DAT_5057_0143 + 0x2b),(char)DAT_5057_0143[0x16],
                               *(undefined1 *)((int)(uint *)param_2 + 0x2b),
                               (char)((uint *)param_2)[0x16]);
        if (iVar10 != 0) {
          if ((*(byte *)((int)(uint *)param_2 + 0x2d) & 4) != 0) {
                    /* WARNING: Subroutine does not return */
            FUN_174e_030b(0x2fd,0x60d9);
          }
          goto LAB_437f_177d;
        }
      }
      else {
        *(byte *)((uint *)param_2 + 0x18) = (byte)((uint *)param_2)[0x18] & 0xfe;
        if (((*(byte *)((int)(uint *)param_2 + 0x2d) & 2) != 0) &&
           (uVar24 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10),
           iVar10 = FUN_141d_0ea1(*(undefined1 *)((int)(uint *)_DAT_5057_0143 + 0x2b),
                                  (char)((uint *)_DAT_5057_0143)[0x16],
                                  *(undefined1 *)((int)(uint *)param_2 + 0x2b),
                                  (char)((uint *)param_2)[0x16]), iVar10 != 0)) {
LAB_437f_177d:
                    /* WARNING: Subroutine does not return */
          FUN_174e_030b(0x31b,0x60d9);
        }
      }
      FUN_3f51_41f9((uint *)param_2,param_2._2_2_,1);
    }
    return (int *)0x1;
  }
  puVar7 = (undefined4 *)
           *(undefined4 *)
            ((int)DAT_50ac_000a + *(int *)((char *)((int)local_a + (int)piVar13) + uVar9 * 8) * 4);
  goto LAB_3f51_1427;
code_r0x00042937:
  local_12 = (uint *)(local_1c._2_2_ - uVar17);
  local_2e = local_2e + -1;
  local_10 = (char *)((uint)local_18 - uVar18);
  goto LAB_3f51_3437;
LAB_3f51_1427:
  local_a = (uint *)puVar7;
  local_8 = (int)((ulong)puVar7 >> 0x10);
  if (local_a == (uint *)0x0 && local_8 == 0) {
    return (int *)0x1;
  }
  uVar6 = *(undefined4 *)((uint)*(byte *)((int)local_a + 0x13) * 4 + 0x4187);
  uVar17 = 0;
  if (*(char *)((int)uVar6 + (uint)*(byte *)((int)local_a + 0x12) * 0xb) == '^') {
LAB_3f51_12fa:
    uVar18 = FUN_141d_2648(*(undefined2 *)(undefined4 *)((int)local_a + 0x14),
                           *(undefined2 *)((int)local_a + 0x16),0x42);
    uVar16 = uVar17 | uVar18;
    if (uVar16 != 0) {
      *(undefined2 *)(uVar18 + 10) = 0x79;
    }
    iVar10 = FUN_141d_2648(*(undefined2 *)(undefined4 *)((int)local_a + 0x14),
                           *(undefined2 *)((int)local_a + 0x16),0x55);
    if (iVar10 != 0 || uVar16 != 0) {
      *(undefined2 *)(iVar10 + 8) = 0;
      *(undefined2 *)(iVar10 + 0xe) = 0;
    }
    uVar8 = FUN_1d01_0eef(uVar21,uVar9);
    *(undefined1 *)((int)DAT_5057_013b + uVar21 * 100 + uVar9 * 2) = uVar8;
    iVar10 = FUN_141d_1a33(uVar21,uVar9);
    if (iVar10 != 0) {
      FUN_1000_11c6(((uVar21 - DAT_5057_0114) + 1) * DAT_6194_098b,
                    ((uVar9 - DAT_5057_0116) + 1) * DAT_6194_09a3);
      DAT_5057_0060 = *(char *)((int)DAT_5057_013b + uVar21 * 100 + uVar9 * 2);
      FUN_4625_0d4c(0,0x60,(char *)s_broad_sword_50ae_43a2 + 5);
    }
    pbVar2 = (byte *)((int)DAT_5057_013b + uVar21 * 100 + uVar9 * 2 + 1);
    *pbVar2 = *pbVar2 | 1;
    return (int *)0x0;
  }
  uVar18 = FUN_141d_2648(*(undefined2 *)(undefined4 *)((int)local_a + 0x14),
                         *(undefined2 *)((int)local_a + 0x16),0x56);
  uVar17 = uVar17 | uVar18;
  if (uVar17 != 0) goto LAB_3f51_12fa;
  puVar7 = (undefined4 *)*puVar7;
  goto LAB_3f51_1427;
switchD_4000_25fc_caseD_8:
  do {
    do {
      local_6 = *(uint **)local_6;
      puVar20 = (uint *)local_6;
      iVar10 = (int)((ulong)local_6 >> 0x10);
      if (puVar20 == (uint *)0x0 && iVar10 == 0) {
        return (int *)0x1;
      }
      uVar17 = FUN_141d_2648(puVar20[10],puVar20[0xb],0x55);
      puVar19 = (uint *)((uint)puVar19 | uVar17);
    } while (puVar19 != (uint *)0x0);
    iVar28 = FUN_141d_2648(puVar20[10],puVar20[0xb],0x8085);
    bVar27 = puVar19 == (uint *)0x0;
    puVar19 = (uint *)0x0;
  } while (bVar27 && iVar28 == 0);
  uVar6 = *(undefined4 *)((uint)*(byte *)((int)puVar20 + 0x13) * 4 + 0x4187);
  *(undefined1 *)((int)DAT_5057_013b + uVar21 * 100 + uVar9 * 2) =
       *(undefined1 *)((int)uVar6 + (uint)(byte)puVar20[9] * 0xb);
  iVar10 = FUN_141d_1a33(uVar21,uVar9);
  if (iVar10 == 0) {
    pbVar2 = (byte *)((int)DAT_5057_013b + uVar21 * 100 + uVar9 * 2 + 1);
    *pbVar2 = *pbVar2 | 1;
  }
  else {
    FUN_1000_11c6(((uVar21 - DAT_5057_0114) + 1) * DAT_6194_098b,
                  ((uVar9 - DAT_5057_0116) + 1) * DAT_6194_09a3);
    DAT_5057_0060 = *(char *)((int)DAT_5057_013b + uVar21 * 100 + uVar9 * 2);
    FUN_4625_0d4c(0,0x60,(char *)s_broad_sword_50ae_43a2 + 5);
  }
  return (int *)0x0;
LAB_3f51_3449:
  FUN_1af5_1e4d(uVar21,uVar9,puVar20,pcVar22);
LAB_3f51_3459:
  if (puVar20[8] == 0x80) {
    return (int *)0x0;
  }
LAB_3f51_3464:
  FUN_141d_2ce5(puVar20,pcVar22,(uint *)param_2,param_2._2_2_);
  return (int *)0x0;
LAB_3f51_0f33:
  while( true ) {
    uVar9 = local_e[2];
    puVar20 = local_e;
    pcVar25 = local_c;
code_r0x0004044a:
    if ((uVar9 == 0 && puVar20[3] == 0) ||
       ((*(uint *)((int)*(undefined4 *)(puVar20 + 2) + 0xc) & 1) == 0)) break;
    puVar1 = local_e + 2;
    local_c = (char *)((ulong)*(uint **)puVar1 >> 0x10);
    local_e = (uint *)*(uint **)puVar1;
  }
LAB_3f51_0f4c:
  FUN_141d_2a22(local_a,iVar12,local_e,local_c);
LAB_3f51_0f9b:
  if ((*(uint *)(uVar21 * 0x21 + 9) & 0x4000) != 0) {
    iVar28 = (int)((ulong)uVar21 * 0x21 >> 0x10);
    iVar10 = FUN_141d_2648(local_a[4],local_a[5],*(undefined2 *)((int)((ulong)uVar21 * 0x21) + 0x15)
                          );
    if (iVar28 == 0 && iVar10 == 0) {
      *(byte *)((int)local_a + 0x2d) =
           *(byte *)((int)local_a + 0x2d) & ~*(byte *)(uVar21 * 0x21 + 0x17);
    }
  }
  if ((*(uint *)(uVar21 * 0x21 + 9) & 0x8000) != 0) {
    iVar28 = (int)((ulong)uVar21 * 0x21 >> 0x10);
    iVar10 = FUN_141d_2648(local_a[4],local_a[5],*(undefined2 *)((int)((ulong)uVar21 * 0x21) + 0x15)
                          );
    if (iVar28 == 0 && iVar10 == 0) {
      *(byte *)(local_a + 0x18) = (byte)local_a[0x18] & ~*(byte *)(uVar21 * 0x21 + 0x17);
    }
  }
  return (int *)0x0;
}

