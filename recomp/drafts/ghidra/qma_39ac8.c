/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_4874_08f9 at 4874:08f9
 * Census entries: 4084:1388
 */


/* WARNING: Removing unreachable block (ram,0x00045e49) */
/* WARNING: Removing unreachable block (ram,0x0004ec96) */
/* WARNING: Removing unreachable block (ram,0x0004ecb3) */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_4874_08f9(int *param_1,int *param_2)

{
  int *piVar1;
  undefined2 *puVar2;
  undefined4 uVar3;
  undefined2 *puVar4;
  undefined4 *puVar5;
  long lVar6;
  bool bVar7;
  char *pcVar8;
  uint uVar9;
  int iVar10;
  uint uVar11;
  int iVar12;
  uint uVar13;
  undefined2 uVar14;
  int *piVar15;
  uint uVar16;
  int iVar17;
  int iVar18;
  undefined2 uVar19;
  undefined2 unaff_SS;
  undefined4 local_3c;
  uint local_36;
  uint local_34;
  uint local_30;
  undefined1 local_26 [14];
  undefined4 uStack_18;
  undefined4 uStack_14;
  char *pcStack_10;
  int iStack_e;
  int iStack_c;
  undefined4 local_a;
  undefined4 local_6;
  
  FUN_1000_109d(0x4fe3);
  FUN_4625_0f4d();
  FUN_1000_1f02(DAT_6194_099d);
  FUN_1000_13b1(1,DAT_6194_099d);
  if (DAT_6194_0971 == 1) {
    iVar17 = 3;
  }
  else {
    iVar17 = 5;
  }
  FUN_1000_133e(DAT_6194_0993 * 0x17,DAT_6194_09a3 / 2,DAT_6194_0993 * 0x24,
                (DAT_6194_09a9 / 2 + iVar17) * 2);
  FUN_1000_133e(DAT_6194_0993 << 2,(DAT_6194_09a9 / 2 + iVar17) * 2,DAT_6194_0993 * 0x18,
                (DAT_6194_09a9 / 2 + iVar17) * 0x13);
  FUN_1000_133e(DAT_6194_0993 * 0x1d,(DAT_6194_09a9 / 2 + iVar17) * 4,DAT_6194_0993 * 0x3e,
                (DAT_6194_09a9 / 2 + iVar17) * 0x14);
  FUN_1000_133e(DAT_6194_0993 * 0x13,(DAT_6194_09a9 / 2 + iVar17) * 0x14,DAT_6194_0993 * 0x27,
                (DAT_6194_09a9 / 2 + iVar17) * 0x16);
  FUN_1000_11c6(DAT_6194_0993 * 0x18,DAT_6194_09a3 / 2 + iVar17);
  FUN_4625_0d4c(DAT_6194_099d,0x26c,0x626a);
  FUN_1000_11c6(DAT_6194_0993 << 4,(DAT_6194_09a9 / 2 + iVar17) * 3);
  FUN_4625_0d4c(DAT_6194_099d,0x27b,0x626a);
  iVar12 = (int)((ulong)DAT_6194_0993 * 0x14 >> 0x10);
  FUN_1000_11c6((int)((ulong)DAT_6194_0993 * 0x14),(DAT_6194_09a9 / 2 + iVar17) * 0x15);
  FUN_4625_0d4c(DAT_6194_099d,0x283,0x626a);
  iVar18 = (int)((ulong)param_1 >> 0x10);
  piVar15 = (int *)param_1;
  local_3c = *(undefined4 *)(piVar15 + 10);
  for (uVar16 = 0; uVar16 < 6; uVar16 = uVar16 + 1) {
    uVar19 = (undefined2)((ulong)local_3c >> 0x10);
    FUN_3bd6_2296(piVar15,iVar18,*(undefined2 *)(uVar16 * 2 + 0x3a),
                  *(undefined1 *)((int)local_3c + 6));
    for (local_34 = 0;
        iVar12 = FUN_2bbc_150a(*(undefined2 *)(uVar16 * 4 + 10),*(undefined2 *)(uVar16 * 4 + 0xc)),
        local_34 < 0xcU - iVar12; local_34 = local_34 + 1) {
      local_26[local_34] = 0x20;
    }
    local_26[local_34] = 0;
    FUN_4f4a_0043(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x299,0x626a,
                  *(undefined2 *)(uVar16 * 4 + 10),*(undefined2 *)(uVar16 * 4 + 0xc),local_26);
    iVar12 = (int)((ulong)DAT_6194_0993 * 5 >> 0x10);
    FUN_1000_11c6((int)((ulong)DAT_6194_0993 * 5),
                  (DAT_6194_09a9 / 2 + iVar17) * uVar16 + (DAT_6194_09a9 / 2 + iVar17) * 5);
    FUN_4625_0d4c(DAT_6194_099d,6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
    local_3c = CONCAT22(uVar19,(int)local_3c + 1);
  }
  while (uVar16 < 0xc) {
    pcVar8 = (char *)s_you_must_have_two_potions__5f81_0601 + 0x19 + uVar16;
    switch(pcVar8) {
    case (char *)0x0:
      return 0;
    case (char *)0x1:
      _pcStack_10 = (char *)CONCAT22(iVar12,pcVar8);
      uVar9 = uVar16;
      if (iVar12 != 0 || pcVar8 != (char *)0x0) {
        if (1 < *(int *)(uVar16 + 0xc)) {
          FUN_4f4a_0043(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x238,0x626a,
                        *(undefined2 *)(uVar16 + 0xc));
                    /* WARNING: Subroutine does not return */
          FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
        }
        uVar9 = 1;
        if (1 < *(int *)(uVar16 + 0xc)) {
          iVar17 = *(int *)(uVar16 + 0xc) + -1;
        }
      }
      iStack_c = 0;
      piVar1 = *(int **)(piVar15 + 0xe);
      if (((((int *)piVar1)[1] == uStack_18._2_2_) && (*piVar1 == (int)uStack_18)) &&
         (uVar19 = (undefined2)((ulong)**(undefined4 **)(piVar15 + 0xe) >> 0x10),
         iVar12 = (int)**(undefined4 **)(piVar15 + 0xe),
         iVar12 = FUN_141d_3151(*(undefined2 *)(iVar12 + 0x14),*(undefined2 *)(iVar12 + 0x16),0x3eb,
                                piVar15,iVar18), iVar12 != 0)) {
        return 0;
      }
      uVar19 = (undefined2)((ulong)*(undefined4 *)(piVar15 + 0xe) >> 0x10);
      iVar12 = (int)*(undefined4 *)(piVar15 + 0xe);
      if ((*(int *)(iVar12 + 6) == uStack_18._2_2_) && (*(int *)(iVar12 + 4) == (int)uStack_18)) {
        piVar1 = *(int **)(piVar15 + 0xe);
        if (((((int *)piVar1)[1] != uStack_18._2_2_) || (*piVar1 != (int)uStack_18)) &&
           (uVar3 = *(undefined4 *)((int)*(undefined4 *)(piVar15 + 0xe) + 4),
           uVar19 = (undefined2)((ulong)uVar3 >> 0x10), iVar12 = (int)uVar3,
           iVar12 = FUN_141d_3151(*(undefined2 *)(iVar12 + 0x14),*(undefined2 *)(iVar12 + 0x16),
                                  0x3eb,piVar15,iVar18), iVar12 != 0)) {
          return 0;
        }
      }
      piVar1 = *(int **)(piVar15 + 0xe);
      iVar12 = ((int *)piVar1)[1];
      if ((iVar12 != uStack_18._2_2_) || (*piVar1 != (int)uStack_18)) {
        uVar19 = (undefined2)((ulong)*(undefined4 *)(piVar15 + 0xe) >> 0x10);
        iVar10 = (int)*(undefined4 *)(piVar15 + 0xe);
        iVar12 = *(int *)(iVar10 + 6);
        if ((iVar12 != uStack_18._2_2_) || (*(int *)(iVar10 + 4) != (int)uStack_18)) {
          iStack_c = 1;
        }
      }
      if (iVar17 == 0) {
        if (iStack_c == 0) {
          piVar1 = *(int **)(piVar15 + 0xe);
          if ((((int *)piVar1)[1] == uStack_18._2_2_) && (*piVar1 == (int)uStack_18)) {
            puVar4 = *(undefined2 **)(piVar15 + 0xe);
            ((undefined2 *)puVar4)[1] = 0;
            *puVar4 = 0;
          }
          uVar19 = (undefined2)((ulong)*(undefined4 *)(piVar15 + 0xe) >> 0x10);
          iVar17 = (int)*(undefined4 *)(piVar15 + 0xe);
          if ((*(int *)(iVar17 + 6) == uStack_18._2_2_) && (*(int *)(iVar17 + 4) == (int)uStack_18))
          {
            uVar19 = (undefined2)((ulong)*(undefined4 *)(piVar15 + 0xe) >> 0x10);
            iVar17 = (int)*(undefined4 *)(piVar15 + 0xe);
            *(undefined2 *)(iVar17 + 6) = 0;
            *(undefined2 *)(iVar17 + 4) = 0;
          }
        }
        else {
          FUN_227b_3327(piVar15,iVar18,(int)uStack_18,uStack_18._2_2_);
        }
      }
      else {
        uVar19 = FUN_227b_3d86((int)uStack_18,uStack_18._2_2_);
        uStack_14 = CONCAT22(iVar12,uVar19);
        uVar19 = (undefined2)((ulong)uStack_18 >> 0x10);
        iVar10 = FUN_141d_2648(*(undefined2 *)((int)uStack_18 + 0x14),
                               *(undefined2 *)((int)uStack_18 + 0x16),10);
        _pcStack_10 = (char *)CONCAT22(iVar12,iVar10);
        *(int *)(iVar10 + 0x12) = iVar17;
        uVar19 = (undefined2)((ulong)uStack_14 >> 0x10);
        pcVar8 = (char *)FUN_141d_2648(*(undefined2 *)((int)uStack_14 + 0x14),
                                       *(undefined2 *)((int)uStack_14 + 0x16),10);
        _pcStack_10 = (char *)CONCAT22(iVar12,pcVar8);
        *(uint *)(pcVar8 + 0x12) = uVar9;
        uStack_18 = uStack_14;
      }
      iVar17 = FUN_227b_3935((int *)param_2,param_2._2_2_,(int)uStack_18,uStack_18._2_2_);
      if (iVar17 == 0) {
        if ((DAT_5057_0145 == param_2._2_2_) && (DAT_5057_0143 == (int *)param_2)) {
          iVar17 = DAT_5057_0145;
          uVar19 = FUN_1d01_05e5((int)uStack_18,uStack_18._2_2_);
          FUN_4f4a_0043(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x25d,0x626a,
                        uVar19,iVar17);
        }
        else if ((DAT_5057_0145 == iVar18) && (DAT_5057_0143 == piVar15)) {
          iVar17 = DAT_5057_0145;
          uVar19 = FUN_1d01_05e5((int)uStack_18,uStack_18._2_2_);
          FUN_4f4a_0043(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x26a,0x626a,
                        uVar19,iVar17);
        }
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
      }
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x24c,0x626a);
    case (char *)0x2:
      in(iVar12);
      uVar19 = 0x626a;
      uVar9 = (uint)*(byte *)((int)piVar15 + 0x2b);
      local_a = (ulong)CONCAT12((char)piVar15[0x16],(char *)local_a);
      iVar18 = 1;
      do {
        if (7 < iVar18) {
          FUN_1af5_1f73(0,0,(int *)param_2,param_2._2_2_,uVar19,iVar17,uVar16);
          return 1;
        }
        for (local_6._0_2_ = (undefined4 *)(uVar9 - iVar18);
            (int)(undefined4 *)local_6 <= (int)(uVar9 + iVar18);
            local_6._0_2_ = (undefined4 *)((int)(undefined4 *)local_6 + 1)) {
          iVar12 = FUN_1af5_1b6a((undefined4 *)local_6,local_a._2_2_ + iVar18);
          if (iVar12 != 0) {
            FUN_1af5_1f73((undefined4 *)local_6,local_a._2_2_ + iVar18,(int *)param_2,param_2._2_2_)
            ;
            return 1;
          }
          iVar12 = FUN_1af5_1b6a((undefined4 *)local_6,local_a._2_2_ - iVar18);
          if (iVar12 != 0) {
            FUN_1af5_1f73((undefined4 *)local_6,local_a._2_2_ - iVar18,(int *)param_2,param_2._2_2_)
            ;
            return 1;
          }
        }
        local_6 = (undefined4 *)CONCAT22(local_a._2_2_ - iVar18,(undefined4 *)local_6);
        while( true ) {
          if (local_a._2_2_ + iVar18 < local_6._2_2_) break;
          iVar12 = FUN_1af5_1b6a(uVar9 + iVar18,local_6._2_2_);
          if (iVar12 != 0) {
            FUN_1af5_1f73(uVar9 + iVar18,local_6._2_2_,(int *)param_2,param_2._2_2_,uVar19,iVar17,
                          uVar16);
            return 1;
          }
          iVar12 = FUN_1af5_1b6a(uVar9 - iVar18,local_6._2_2_);
          if (iVar12 != 0) {
            FUN_1af5_1f73(uVar9 - iVar18,local_6._2_2_,(int *)param_2,param_2._2_2_);
            return 1;
          }
          local_6 = (undefined4 *)CONCAT22(local_6._2_2_ + 1,(undefined4 *)local_6);
        }
        iVar18 = iVar18 + 1;
      } while( true );
    case (char *)0x3:
      for (; iVar17 = 0x1e00, iVar18 != 0; iVar18 = iVar18 + -1) {
        do {
          iVar17 = iVar17 + -1;
        } while (iVar17 != 0);
      }
      return 0x1e00;
    case (char *)0x4:
      local_a._0_2_ = pcVar8;
      local_a._2_2_ = iVar12;
      if (pcVar8 == (char *)0x0 && iVar12 == 0) {
        DAT_626a_0040 = (uint)*(byte *)((int)piVar15 + 0x2f);
        iVar12 = FUN_174e_0573(0x14);
        if (iVar12 < 0x12) {
          piVar1 = (int *)(DAT_626a_0040 * 6 + 0xe);
          *piVar1 = *piVar1 + iVar17;
          if (*(int *)(DAT_626a_0040 * 6 + 0xe) < 0x65) {
            uVar19 = *(undefined2 *)(DAT_626a_0040 * 6 + 0xe);
          }
          else {
            uVar19 = 100;
          }
          *(undefined2 *)(DAT_626a_0040 * 6 + 0xe) = uVar19;
        }
        iVar17 = FUN_3bd6_2237(piVar15,iVar18);
        piVar15[0x12] = piVar15[0x12] + iVar17 * 3;
        return 1;
      }
      piVar1 = *(int **)(piVar15 + 0xe);
      iVar17 = ((int *)piVar1)[1];
      if ((iVar17 != iVar12) || ((char *)*piVar1 != pcVar8)) {
        uVar19 = (undefined2)((ulong)*(undefined4 *)(piVar15 + 0xe) >> 0x10);
        iVar10 = (int)*(undefined4 *)(piVar15 + 0xe);
        iVar17 = *(int *)(iVar10 + 6);
        if ((iVar17 != iVar12) || ((char *)*(int *)(iVar10 + 4) != pcVar8)) {
          FUN_227b_3327(piVar15,iVar18,pcVar8,iVar12);
          goto LAB_4ac8_0cd3;
        }
      }
      iVar12 = FUN_141d_2648(*(undefined2 *)(uVar16 + 0xe),*(undefined2 *)(uVar16 + 0x10),0x80);
      if (iVar17 != 0 || iVar12 != 0) {
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b(0x254,0x626a);
      }
      piVar1 = *(int **)(piVar15 + 0xe);
      if ((((int *)piVar1)[1] == local_a._2_2_) && ((char *)*piVar1 == (char *)local_a)) {
        puVar4 = *(undefined2 **)(piVar15 + 0xe);
        FUN_141d_3223(*puVar4,((undefined2 *)puVar4)[1],0x3eb);
        puVar4 = *(undefined2 **)(piVar15 + 0xe);
        ((undefined2 *)puVar4)[1] = 0;
        *puVar4 = 0;
        uVar19 = (undefined2)((ulong)*(undefined4 *)(piVar15 + 0xe) >> 0x10);
        iVar17 = (int)*(undefined4 *)(piVar15 + 0xe);
        if ((*(int *)(iVar17 + 6) == local_a._2_2_) &&
           ((char *)*(int *)(iVar17 + 4) == (char *)local_a)) {
          uVar19 = (undefined2)((ulong)*(undefined4 *)(piVar15 + 0xe) >> 0x10);
          iVar17 = (int)*(undefined4 *)(piVar15 + 0xe);
          *(undefined2 *)(iVar17 + 6) = 0;
          *(undefined2 *)(iVar17 + 4) = 0;
        }
      }
      uVar19 = (undefined2)((ulong)*(undefined4 *)(piVar15 + 0xe) >> 0x10);
      iVar17 = (int)*(undefined4 *)(piVar15 + 0xe);
      if ((*(int *)(iVar17 + 6) == local_a._2_2_) &&
         ((char *)*(int *)(iVar17 + 4) == (char *)local_a)) {
        puVar4 = *(undefined2 **)(piVar15 + 0xe);
        FUN_141d_3223(*puVar4,((undefined2 *)puVar4)[1],0x3eb);
        uVar19 = (undefined2)((ulong)*(undefined4 *)(piVar15 + 0xe) >> 0x10);
        iVar17 = (int)*(undefined4 *)(piVar15 + 0xe);
        *(undefined2 *)(iVar17 + 6) = 0;
        *(undefined2 *)(iVar17 + 4) = 0;
      }
LAB_4ac8_0cd3:
      puVar5 = *(undefined4 **)((char *)local_a + 0x14);
      while( true ) {
        local_6._0_2_ = (undefined4 *)puVar5;
        local_6._2_2_ = (int)((ulong)puVar5 >> 0x10);
        if ((undefined4 *)local_6 == (undefined4 *)0x0 && local_6._2_2_ == 0) break;
        puVar5 = (undefined4 *)*puVar5;
      }
      local_6 = puVar5;
      FUN_1af5_1e4d(*(undefined1 *)((int)piVar15 + 0x2b),(char)piVar15[0x16],(char *)local_a,
                    local_a._2_2_);
      FUN_3bd6_000b((char *)local_a,local_a._2_2_,1);
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x264,0x626a);
    case (char *)0x5:
      iVar17 = *param_1;
      ((int *)param_2)[1] = piVar15[1];
      *param_2 = iVar17;
      ((int *)param_2)[3] = 0;
      ((int *)param_2)[2] = 0;
      if (*param_1 != 0 || piVar15[1] != 0) {
        uVar19 = (undefined2)((ulong)*(undefined4 *)param_2 >> 0x10);
        iVar17 = (int)*(undefined4 *)param_2;
        *(int *)(iVar17 + 6) = param_2._2_2_;
        *(undefined2 *)(iVar17 + 4) = (int *)param_2;
      }
      piVar15[1] = param_2._2_2_;
      *param_1 = (int)(int *)param_2;
      return 0;
    default:
      for (local_34 = 0;
          iVar12 = FUN_2bbc_150a(*(undefined2 *)(uVar16 * 4 + 10),*(undefined2 *)(uVar16 * 4 + 0xc))
          , local_34 < 0xcU - iVar12; local_34 = local_34 + 1) {
        local_26[local_34] = 0x20;
      }
      local_26[local_34] = 0;
      FUN_4f4a_0043(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x299,0x626a,
                    *(undefined2 *)(uVar16 * 4 + 10),*(undefined2 *)(uVar16 * 4 + 0xc),local_26);
      iVar12 = (int)((ulong)DAT_6194_0993 * 5 >> 0x10);
      FUN_1000_11c6((int)((ulong)DAT_6194_0993 * 5),
                    (DAT_6194_09a9 / 2 + iVar17) * uVar16 + (DAT_6194_09a9 / 2 + iVar17) * 5);
      FUN_4625_0d4c(DAT_6194_099d,6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
      uVar16 = uVar16 + 1;
    }
  }
  FUN_1000_11c6(DAT_6194_0993 * 0x1e,(DAT_6194_09a9 / 2 + iVar17) * 5);
  uVar3 = *(undefined4 *)((uint)*(byte *)((int)piVar15 + 0x27) * 0xc + 0x3144);
  uVar19 = (undefined2)((ulong)uVar3 >> 0x10);
  puVar2 = (undefined2 *)((int)uVar3 + (uint)*(byte *)(piVar15 + 0x13) * 0x32);
  uVar16 = 0;
  while( true ) {
    bVar7 = true;
    uVar9 = FUN_141d_2648(piVar15[4],piVar15[5],0x43d);
    uVar13 = uVar16 | uVar9;
    if (uVar13 == 0) break;
    uVar14 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
    uVar11 = FUN_141d_2648(((int *)_DAT_5057_0143)[4],((int *)_DAT_5057_0143)[5],0x39);
    uVar13 = uVar13 | uVar11;
    if (uVar13 == 0) {
      bVar7 = false;
      FUN_4f4a_0043(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x2a5,0x626a,0x2b3,
                    0x626a);
      FUN_4625_0d4c(DAT_6194_099d,6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
      FUN_1000_11c6(DAT_6194_0993 * 0x1e,(DAT_6194_09a9 / 2 + iVar17) * 6);
      FUN_4f4a_0043(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x2b9,0x626a,0x2c7,
                    0x626a);
      goto LAB_4874_101d;
    }
    FUN_141d_2a22(piVar15,iVar18,uVar9,uVar16);
    uVar16 = uVar13;
    if (*(char *)((int)piVar15 + 0x27) == '\a') {
      *(undefined1 *)(piVar15 + 0x17) = 0xa8;
    }
    else if (*(char *)((int)piVar15 + 0x27) == '\b') {
      *(undefined1 *)(piVar15 + 0x17) = 0xeb;
    }
  }
  iVar12 = (uint)*(byte *)((int)piVar15 + 0x27) * 0xc;
  FUN_4f4a_0043(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x2a5,0x626a,
                *(undefined2 *)(iVar12 + 0x313e),*(undefined2 *)(iVar12 + 0x3140));
  FUN_4625_0d4c(DAT_6194_099d,6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
  FUN_1000_11c6(DAT_6194_0993 * 0x1e,(DAT_6194_09a9 / 2 + iVar17) * 6);
  FUN_4f4a_0043(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x2b9,0x626a,
                *(undefined2 *)CONCAT22(uVar19,puVar2),puVar2[1]);
LAB_4874_101d:
  FUN_4625_0d4c(DAT_6194_099d,6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
  FUN_1000_11c6(DAT_6194_0993 * 0x1e,(DAT_6194_09a9 / 2 + iVar17) * 7);
  FUN_4f4a_0043(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x2d3,0x626a,
                (char)piVar15[0x14]);
  FUN_4625_0d4c(DAT_6194_099d,6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
  uVar14 = (undefined2)((ulong)DAT_6194_0993 * 0x1e >> 0x10);
  FUN_1000_11c6((int)((ulong)DAT_6194_0993 * 0x1e),(DAT_6194_09a9 / 2 + iVar17) * 8);
  uVar19 = FUN_1f48_0006(piVar15,iVar18);
  FUN_4f4a_0043(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x2e1,0x626a,uVar19,
                uVar14);
  FUN_4625_0d4c(DAT_6194_099d,6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
  uVar16 = (uint)((ulong)DAT_6194_0993 * 0x1e >> 0x10);
  FUN_1000_11c6((int)((ulong)DAT_6194_0993 * 0x1e),(DAT_6194_09a9 / 2 + iVar17) * 9);
  FUN_4f4a_0043(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x2ef,0x626a);
  if (bVar7) {
    bVar7 = false;
    local_36 = 10;
    for (uVar9 = 0; uVar9 < 7; uVar9 = uVar9 + 1) {
      if (uVar9 < 4) {
        local_30 = (uint)*(byte *)((int)piVar15 + 0x2d) & *(uint *)(uVar9 * 4 + 0x86);
      }
      else {
        local_30 = (uint)*(byte *)(piVar15 + 0x18) & *(uint *)(uVar9 * 4 + 0x86);
      }
      if (local_30 != 0) {
        FUN_2bbc_1498(local_26);
        iVar12 = FUN_2bbc_150a(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
        iVar10 = FUN_2bbc_150a(local_26);
        uVar16 = iVar12 + iVar10;
        if (uVar16 < 0x24) {
          FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,local_26);
          FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x2fd,0x626a);
        }
        else {
          FUN_4625_0d4c(DAT_6194_099d,6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
          lVar6 = (ulong)(uint)(DAT_6194_09a9 / 2 + iVar17) * (ulong)local_36;
          uVar16 = (uint)((ulong)lVar6 >> 0x10);
          FUN_1000_11c6(DAT_6194_0993 << 5,(int)lVar6);
          local_36 = local_36 + 1;
          FUN_4f4a_0043(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x2fb,0x626a,
                        local_26);
        }
        bVar7 = true;
      }
    }
    for (uVar9 = 0; uVar9 < 0x1e; uVar9 = uVar9 + 1) {
      uVar13 = uVar16;
      if (*(int *)(uVar9 * 2 + 0x4a) != 0) {
        uVar11 = FUN_141d_2648(piVar15[4],piVar15[5],*(undefined2 *)(uVar9 * 2 + 0x4a));
        uVar13 = uVar16 | uVar11;
        if ((uVar13 != 0) && (*(int *)(uVar11 + 0x12) != 0)) {
          FUN_2bbc_1498(local_26);
          iVar12 = FUN_2bbc_150a(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
          iVar10 = FUN_2bbc_150a(local_26);
          uVar13 = iVar12 + iVar10;
          if (uVar13 < 0x24) {
            FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,local_26);
            FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x2fd,0x626a);
          }
          else {
            FUN_4625_0d4c(DAT_6194_099d,6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
            lVar6 = (ulong)(uint)(DAT_6194_09a9 / 2 + iVar17) * (ulong)local_36;
            uVar13 = (uint)((ulong)lVar6 >> 0x10);
            FUN_1000_11c6(DAT_6194_0993 << 5,(int)lVar6);
            local_36 = local_36 + 1;
            FUN_4f4a_0043(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x2fb,0x626a,
                          local_26);
          }
          bVar7 = true;
        }
      }
      uVar16 = uVar13;
    }
    iVar18 = FUN_141d_2648(piVar15[4],piVar15[5],0x59);
    if ((uVar16 != 0 || iVar18 != 0) && (*(int *)(iVar18 + 0x12) < 100)) {
      iVar18 = FUN_2bbc_150a(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
      iVar12 = FUN_2bbc_150a(0x2ff,0x626a);
      if ((uint)(iVar18 + iVar12) < 0x24) {
        FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x2ff,0x626a);
        FUN_4625_0d4c(DAT_6194_099d,6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
      }
      else {
        FUN_4625_0d4c(DAT_6194_099d,6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
        FUN_1000_11c6(DAT_6194_0993 << 5,(DAT_6194_09a9 / 2 + iVar17) * local_36);
        FUN_4625_0d4c(DAT_6194_099d,0x2ff,0x626a);
      }
      goto LAB_4874_14e8;
    }
    if (!bVar7) goto LAB_4874_14e8;
    iVar17 = FUN_2bbc_150a(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
    *(undefined1 *)(iVar17 + 5) = 0;
  }
  FUN_4625_0d4c(DAT_6194_099d,6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
LAB_4874_14e8:
  FUN_4874_0638();
  FUN_1000_109d();
  FUN_4625_0f4d();
  return 0;
}

