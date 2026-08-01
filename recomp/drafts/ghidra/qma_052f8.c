/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_141d_1128 at 141d:1128
 * Census entries: 0C2D:1128
 */


/* WARNING: Instruction at (ram,0x00015912) overlaps instruction at (ram,0x00015910)
    */
/* WARNING: Unable to track spacebase fully for stack */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int * __cdecl16far FUN_141d_1128(char *param_1,undefined4 param_2)

{
  undefined2 *puVar1;
  byte *pbVar2;
  uint *puVar3;
  char *pcVar4;
  byte bVar5;
  code *pcVar6;
  undefined4 *puVar7;
  int *piVar8;
  long lVar9;
  bool bVar10;
  char cVar11;
  int iVar12;
  int iVar13;
  int iVar14;
  int *piVar15;
  undefined1 uVar16;
  undefined2 extraout_DX;
  undefined2 extraout_DX_00;
  uint uVar17;
  uint uVar18;
  int *piVar19;
  char *pcVar20;
  char *pcVar21;
  int *piVar22;
  undefined1 *puVar23;
  undefined1 *puVar24;
  undefined1 *puVar25;
  undefined1 *puVar26;
  undefined1 *puVar27;
  undefined1 *puVar28;
  undefined1 *puVar29;
  int unaff_SI;
  int *piVar30;
  undefined1 *puVar31;
  uint unaff_DI;
  uint uVar32;
  undefined4 *puVar33;
  undefined2 uVar34;
  undefined4 *puVar35;
  undefined2 uVar36;
  int *unaff_SS;
  undefined4 uVar37;
  char *pcVar38;
  int local_20;
  uint local_1e;
  int local_1c;
  undefined4 local_1a;
  uint *local_16;
  undefined4 *puStack_14;
  undefined2 local_12;
  char *local_10;
  int *local_e;
  int *piStack_c;
  int *local_a;
  int *piStack_8;
  undefined4 local_6;
  
  puVar28 = &stack0xfffe;
  pcVar38 = (char *)0x4fe3;
  puVar33 = (undefined4 *)((ulong)param_1 >> 0x10);
  pcVar21 = (char *)param_1;
  piVar30 = (int *)(uint)(byte)pcVar21[0x2b];
  uVar32 = (uint)(byte)pcVar21[0x2c];
  iVar12 = FUN_174e_2374(piVar30,uVar32);
  if ((((iVar12 != 0) &&
       (uVar17 = (int)param_2 - (int)piVar30 >> 0xf,
       (int)(((int)param_2 - (int)piVar30 ^ uVar17) - uVar17) < 0xd)) &&
      (uVar17 = (int)(param_2._2_2_ - uVar32) >> 0xf,
      (int)((param_2._2_2_ - uVar32 ^ uVar17) - uVar17) < 0xd)) && ((pcVar21[0x30] & 0x80U) == 0)) {
    local_1c = FUN_44f9_0005(pcVar21,puVar33);
    local_1c = 100 - local_1c;
    iVar12 = param_2._2_2_;
    iVar13 = FUN_31b3_1c30((int)param_2);
    if (local_1c <= iVar13) {
      local_1e = (uint)((pcVar21[0x2d] & 8U) != 0);
      local_16 = (uint *)((int)param_2 - (int)piVar30);
      puStack_14 = (undefined4 *)(param_2._2_2_ - uVar32);
      local_1a = (uint *)CONCAT22(puStack_14,local_16);
      uVar17 = (int)local_16 >> 0xf;
      iVar13 = ((uint)local_16 ^ uVar17) - uVar17;
      uVar18 = (int)puStack_14 >> 0xf;
      iVar14 = ((uint)puStack_14 ^ uVar18) - uVar18;
      if ((int)local_16 < 1) {
        local_12 = 0xffff;
      }
      else {
        local_12 = 1;
      }
      if ((int)puStack_14 < 1) {
        local_10 = (char *)0xffff;
      }
      else {
        local_10 = (char *)0x1;
      }
      piVar19 = (int *)((int)local_16 * uVar32 - (int)puStack_14 * (int)piVar30);
      if (iVar13 == iVar14) {
        piStack_c = (int *)0x1;
      }
      if (iVar13 < iVar14) {
        piStack_c = (int *)((char *)s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004 + 4);
      }
      if (iVar14 < iVar13) {
        piStack_c = (int *)((char *)s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004 + 0xc);
      }
      if (((uint)local_16 ^ uVar17) == uVar17) {
        piStack_c = (int *)&DAT_4fe3_0002;
      }
      puVar35 = puVar33;
      local_e = piVar19;
      if (((uint)puStack_14 ^ uVar18) == uVar18) {
        piStack_c = (int *)s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004;
      }
      do {
        if (((uint *)local_1a == (uint *)0x0) && (local_1a._2_2_ == 0)) {
          return (int *)0x1;
        }
        piVar15 = (int *)((int)piStack_c + -1);
        if (piVar15 < (char *)s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004 + 0xc) {
          piVar22 = (int *)((int)piVar15 * 2);
          uVar34 = 0x1000;
          uVar17 = uVar32;
          pcVar20 = (char *)s_broad_sword_50ae_43a2 + 5;
          switch(piVar15) {
          case (int *)0x0:
            *(char *)((int)piVar15 + (uint)*(byte *)((int)param_2 + 0x2c) * 2 + (int)DAT_5057_013b)
                 = (char)pcVar38;
            if (((*(byte *)((int)param_2 + 0x30) & 0x10) == 0) &&
               ((*(byte *)((int)param_2 + 0x30) & 0x20) == 0)) {
              puVar7 = (undefined4 *)
                       *(undefined4 *)
                        ((int)_DAT_5057_000a +
                        *(int *)((int)DAT_5057_0108 + (int)pcVar21 * 400 + (int)puVar33 * 8) * 4);
              piStack_8 = (int *)((ulong)puVar7 >> 0x10);
              local_a = (int *)puVar7;
              while( true ) {
                if (local_a == (int *)0x0 && piStack_8 == (int *)0x0) break;
                if ((DAT_5057_0145 == param_2._2_2_) && (DAT_5057_0143 == (int)param_2)) {
                  FUN_141d_3151(*(undefined2 *)(undefined4 *)((int)local_a + 0x14),
                                *(undefined2 *)((int)local_a + 0x16),0x45e,(int)param_2,
                                param_2._2_2_);
                }
                FUN_141d_3151(*(undefined2 *)(undefined4 *)((int)local_a + 0x14),
                              *(undefined2 *)((int)local_a + 0x16),0x3f1,(int)param_2,param_2._2_2_)
                ;
                puVar7 = (undefined4 *)CONCAT22(piStack_8,local_a);
                piStack_8 = (int *)((ulong)*puVar7 >> 0x10);
                local_a = (int *)(undefined4 *)*puVar7;
              }
              uVar37 = *(undefined4 *)
                        ((int)_DAT_5057_0012 +
                        *(int *)((int)DAT_5057_0108 + (int)pcVar21 * 400 + (int)puVar33 * 8 + 4) * 4
                        );
              local_6._0_2_ = (char *)uVar37;
              local_6._2_2_ = (undefined2 *)((ulong)uVar37 >> 0x10);
              if ((char *)local_6 != (char *)0x0 || local_6._2_2_ != (undefined2 *)0x0) {
                if ((DAT_5057_0145 == param_2._2_2_) && (DAT_5057_0143 == (int)param_2)) {
                  FUN_141d_3151((char *)local_6,local_6._2_2_,0x45e,(int)param_2,param_2._2_2_);
                }
                FUN_141d_3151((char *)local_6,local_6._2_2_,0x3f1,(int)param_2,param_2._2_2_);
              }
            }
            return (int *)0x0;
          case (int *)0x1:
            uVar34 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
            uVar32 = FUN_141d_0ea1(*(undefined1 *)((int)_DAT_5057_0143 + 0x2b),
                                   *(undefined1 *)((int)_DAT_5057_0143 + 0x2c),
                                   *(undefined1 *)((int)piVar22 + 0x2b),(uint)piVar15 & 0xff);
            uVar32 = (uint)piVar19 | uVar32;
            if (uVar32 != 0) {
              FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x1b9,
                            (char *)s_broad_sword_50ae_43a2 + 5);
              uVar34 = FUN_1f48_005f(pcVar21,puVar33);
              FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uVar34,uVar32
                           );
              FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x1be,
                            (char *)s_broad_sword_50ae_43a2 + 5);
                    /* WARNING: Subroutine does not return */
              FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
            }
            return (int *)0x1;
          case (int *)0x2:
            FUN_2bbc_14ca(0x42ea,(char *)s_broad_sword_50ae_43a2 + 5,piVar15,iVar12);
            uVar34 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
            piStack_c = (int *)FUN_141d_2648(*(undefined2 *)((int)_DAT_5057_0143 + 8),
                                             *(undefined2 *)((int)_DAT_5057_0143 + 10),0xa8);
            piVar30 = (int *)((uint)piVar19 | (uint)piStack_c);
            if ((piVar30 != (int *)0x0) &&
               (*(int *)(pcVar21 + 8) <= *(int *)((int)piStack_c + 0x12))) {
              *(uint *)(pcVar21 + 0x10) = *(uint *)(pcVar21 + 0x10) | 2;
            }
            if (*(int *)(pcVar21 + 8) < (int)(*(byte *)((int)DAT_5057_0135 + 0x28) - 7)) {
              *(uint *)(pcVar21 + 0x10) = *(uint *)(pcVar21 + 0x10) | 2;
            }
            local_a = piVar19;
            if (((*(uint *)(pcVar21 + 0x10) & 2) == 0) || ((*(uint *)(pcVar21 + 0x10) & 8) == 0)) {
              uVar37 = *(undefined4 *)((uint)(byte)pcVar21[0x13] * 4 + 0x4187);
              local_e = (int *)((ulong)uVar37 >> 0x10);
              local_10 = (char *)((int)uVar37 + (uint)(byte)pcVar21[0x12] * 0xb);
              local_12 = (undefined2)((ulong)*(undefined4 *)((int)local_10 + 5) >> 0x10);
              uVar17 = 0;
              puStack_14 = (undefined4 *)
                           ((int)*(undefined4 *)((int)local_10 + 5) +
                           (uint)(byte)pcVar21[0xf] * 0x21);
              uVar37 = *puStack_14;
              FUN_2bbc_14ca(0x42ea,(char *)s_broad_sword_50ae_43a2 + 5,0x5196,
                            (char *)s_broad_sword_50ae_43a2 + 5);
              FUN_2bbc_14ca(0x42ea,(char *)s_broad_sword_50ae_43a2 + 5,(int)uVar37,
                            (int)((ulong)uVar37 >> 0x10));
              if (uVar32 != 0) {
                FUN_2bbc_14ca(0x42ea,(char *)s_broad_sword_50ae_43a2 + 5,0x4541,
                              (char *)s_broad_sword_50ae_43a2 + 5);
              }
            }
            else {
              piStack_c = (int *)FUN_141d_2648(*(undefined2 *)(pcVar21 + 0x14),
                                               *(undefined2 *)(pcVar21 + 0x16),0x1c);
              local_a = piVar30;
              while (piStack_c != (int *)0x0 || local_a != (int *)0x0) {
                lVar9 = (ulong)*(uint *)((int)piStack_c + 0xe) * 0x21;
                piVar30 = (int *)((ulong)lVar9 >> 0x10);
                uVar37 = *(undefined4 *)((int)lVar9 + 5);
                FUN_2bbc_14ca(0x42ea,(char *)s_broad_sword_50ae_43a2 + 5,(int)uVar37,
                              (int)((ulong)uVar37 >> 0x10));
                puVar7 = (undefined4 *)CONCAT22(local_a,piStack_c);
                local_a = (int *)((ulong)*puVar7 >> 0x10);
                piStack_c = (int *)(undefined4 *)*puVar7;
                if (piStack_c != (int *)0x0 || local_a != (int *)0x0) {
                  piStack_c = (int *)FUN_141d_2648(piStack_c,local_a,0x1c);
                  local_a = piVar30;
                }
              }
              piStack_c = (int *)FUN_141d_2648(*(undefined2 *)(pcVar21 + 0x14),
                                               *(undefined2 *)(pcVar21 + 0x16),0x8d);
              piVar19 = (int *)((uint)piVar30 | (uint)piStack_c);
              local_a = piVar30;
              if (piVar19 == (int *)0x0) {
                uVar37 = *(undefined4 *)((uint)(byte)pcVar21[0x13] * 4 + 0x4187);
                local_e = (int *)((ulong)uVar37 >> 0x10);
                local_10 = (char *)((int)uVar37 + (uint)(byte)pcVar21[0x12] * 0xb);
                local_12 = (undefined2)((ulong)*(undefined4 *)((int)local_10 + 5) >> 0x10);
                piVar30 = (int *)0x0;
                puStack_14 = (undefined4 *)
                             ((int)*(undefined4 *)((int)local_10 + 5) +
                             (uint)(byte)pcVar21[0xf] * 0x21);
                FUN_2bbc_14ca(0x42ea,(char *)s_broad_sword_50ae_43a2 + 5,0x5196,
                              (char *)s_broad_sword_50ae_43a2 + 5);
                FUN_2bbc_14ca(0x42ea,(char *)s_broad_sword_50ae_43a2 + 5,
                              *(undefined2 *)CONCAT22(local_12,puStack_14),
                              *(undefined2 *)((int)puStack_14 + 2));
              }
              else {
                uVar34 = FUN_1f48_03c0(pcVar21,puVar33,piStack_c,piVar30);
                piVar30 = piVar19;
                FUN_2bbc_14ca(0x42ea,(char *)s_broad_sword_50ae_43a2 + 5,0x5196,
                              (char *)s_broad_sword_50ae_43a2 + 5);
                FUN_2bbc_14ca(0x42ea,(char *)s_broad_sword_50ae_43a2 + 5,uVar34,piVar19);
              }
              if (uVar32 != 0) {
                FUN_2bbc_14ca(0x42ea,(char *)s_broad_sword_50ae_43a2 + 5,0x4541,
                              (char *)s_broad_sword_50ae_43a2 + 5);
              }
              if ((*(uint *)(pcVar21 + 0x10) & 0x200) != 0) {
                iVar12 = 0;
                for (piStack_c = (int *)FUN_141d_2648(*(undefined2 *)(pcVar21 + 0x14),
                                                      *(undefined2 *)(pcVar21 + 0x16),0x9b);
                    local_a = piVar30, piStack_c != (undefined2 *)0x0 || piVar30 != (int *)0x0;
                    piStack_c = (int *)FUN_141d_2648(*(undefined2 *)CONCAT22(piVar30,piStack_c),
                                                     piStack_c[1],0x9b)) {
                  iVar12 = iVar12 + piStack_c[9];
                }
                if (iVar12 < 0) {
                  FUN_2bbc_14ca(0x42ea,(char *)s_broad_sword_50ae_43a2 + 5,0x5196,
                                (char *)s_broad_sword_50ae_43a2 + 5);
                }
                else {
                  FUN_2bbc_14ca(0x42ea,(char *)s_broad_sword_50ae_43a2 + 5,
                                (char *)s_pair_of_moccocins_50ae_4531 + 1,
                                (char *)s_broad_sword_50ae_43a2 + 5);
                }
                uVar34 = FUN_4d8a_0097(iVar12,&local_1e);
                FUN_2bbc_14ca(0x42ea,(char *)s_broad_sword_50ae_43a2 + 5,uVar34,piVar30);
              }
              if ((*(uint *)(pcVar21 + 0x10) & 0x100) != 0) {
                iVar12 = 0;
                for (piStack_c = (int *)FUN_141d_2693(*(undefined2 *)(pcVar21 + 0x14),
                                                      *(undefined2 *)(pcVar21 + 0x16),0x408);
                    local_a = piVar30, piStack_c != (undefined2 *)0x0 || piVar30 != (int *)0x0;
                    piStack_c = (int *)FUN_141d_2693(*(undefined2 *)CONCAT22(piVar30,piStack_c),
                                                     piStack_c[1],0x408)) {
                  iVar12 = iVar12 + piStack_c[9];
                }
                if (iVar12 < 0) {
                  FUN_2bbc_14ca(0x42ea,(char *)s_broad_sword_50ae_43a2 + 5,0x5196,
                                (char *)s_broad_sword_50ae_43a2 + 5);
                }
                else {
                  FUN_2bbc_14ca(0x42ea,(char *)s_broad_sword_50ae_43a2 + 5,
                                (char *)s_pair_of_moccocins_50ae_4531 + 1,
                                (char *)s_broad_sword_50ae_43a2 + 5);
                }
                uVar34 = FUN_4d8a_0097(iVar12,&local_1e);
                FUN_2bbc_14ca(0x42ea,(char *)s_broad_sword_50ae_43a2 + 5,uVar34,piVar30);
                iVar12 = 0;
                for (piStack_c = (int *)FUN_141d_2693(*(undefined2 *)(pcVar21 + 0x14),
                                                      *(undefined2 *)(pcVar21 + 0x16),0x409);
                    local_a = piVar30, piStack_c != (undefined2 *)0x0 || piVar30 != (int *)0x0;
                    piStack_c = (int *)FUN_141d_2693(*(undefined2 *)CONCAT22(piVar30,piStack_c),
                                                     piStack_c[1],0x409)) {
                  iVar12 = iVar12 + piStack_c[9];
                }
                if (iVar12 < 0) {
                  FUN_2bbc_14ca(0x42ea,(char *)s_broad_sword_50ae_43a2 + 5,0x5196,
                                (char *)s_broad_sword_50ae_43a2 + 5);
                }
                else {
                  FUN_2bbc_14ca(0x42ea,(char *)s_broad_sword_50ae_43a2 + 5,
                                (char *)s_pair_of_moccocins_50ae_4531 + 1,
                                (char *)s_broad_sword_50ae_43a2 + 5);
                }
                uVar34 = FUN_4d8a_0097(iVar12,&local_1e);
                FUN_2bbc_14ca(0x42ea,(char *)s_broad_sword_50ae_43a2 + 5,uVar34,piVar30);
              }
              piStack_c = (int *)FUN_141d_2648(*(undefined2 *)(pcVar21 + 0x14),
                                               *(undefined2 *)(pcVar21 + 0x16),0x2d);
              bVar10 = true;
              local_a = piVar30;
              while (piStack_c != (int *)0x0 || local_a != (int *)0x0) {
                if (bVar10) {
                  FUN_2bbc_14ca(0x42ea,(char *)s_broad_sword_50ae_43a2 + 5,&local_6);
                  bVar10 = false;
                  if (piStack_c != (int *)0x0 || local_a != (int *)0x0) {
                    FUN_2bbc_14ca(0x42ea,(char *)s_broad_sword_50ae_43a2 + 5,
                                  (char *)s_pair_of_moccocins_50ae_4531 + 4,
                                  (char *)s_broad_sword_50ae_43a2 + 5);
                    piStack_8 = *(int **)(pcVar21 + 8);
                    FUN_4f4a_0043(&local_1e);
                    FUN_2bbc_14ca(0x42ea,(char *)s_broad_sword_50ae_43a2 + 5,&local_1e);
                  }
                }
                else {
                  FUN_2bbc_14ca(0x42ea,(char *)s_broad_sword_50ae_43a2 + 5,
                                (char *)s_pair_of_moccocins_50ae_4531 + 10,
                                (char *)s_broad_sword_50ae_43a2 + 5);
                }
                lVar9 = (ulong)*(uint *)((int)piStack_c + 0xe) * 0x21;
                piVar30 = (int *)((ulong)lVar9 >> 0x10);
                iVar12 = (int)lVar9;
                FUN_2bbc_14ca(0x42ea,(char *)s_broad_sword_50ae_43a2 + 5,*(undefined2 *)(iVar12 + 5)
                              ,*(undefined2 *)(iVar12 + 7));
                puVar7 = (undefined4 *)CONCAT22(local_a,piStack_c);
                local_a = (int *)((ulong)*puVar7 >> 0x10);
                piStack_c = (int *)(undefined4 *)*puVar7;
                if (piStack_c != (int *)0x0 || local_a != (int *)0x0) {
                  piStack_c = (int *)FUN_141d_2648(piStack_c,local_a,0x2d);
                  local_a = piVar30;
                }
              }
              piStack_c = (int *)FUN_141d_2648(*(undefined2 *)(pcVar21 + 0x14),
                                               *(undefined2 *)(pcVar21 + 0x16),0xc);
              uVar17 = (uint)piVar30 | (uint)piStack_c;
              local_a = piVar30;
              if (uVar17 != 0) {
                FUN_2bbc_14ca(0x42ea,(char *)s_broad_sword_50ae_43a2 + 5,
                              (char *)s_pair_of_moccocins_50ae_4531 + 0xc,
                              (char *)s_broad_sword_50ae_43a2 + 5);
                uVar34 = FUN_4d8a_0097(*(undefined2 *)((int)piStack_c + 0x12),&local_1e);
                FUN_2bbc_14ca(0x42ea,(char *)s_broad_sword_50ae_43a2 + 5,uVar34,uVar17);
                FUN_2bbc_14ca(0x42ea,(char *)s_broad_sword_50ae_43a2 + 5,
                              (char *)s_morning_star_50ae_44d8 + 3,
                              (char *)s_broad_sword_50ae_43a2 + 5);
              }
            }
            if ((*(uint *)(pcVar21 + 0x10) & 4) != 0) {
              FUN_2bbc_14ca(0x42ea,(char *)s_broad_sword_50ae_43a2 + 5,
                            (char *)s_pair_of_moccocins_50ae_4531 + 0xf,
                            (char *)s_broad_sword_50ae_43a2 + 5);
            }
            uVar34 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
            iVar12 = (int)_DAT_5057_0143;
            if (((*(byte *)(iVar12 + 0x2d) & 0x10) != 0) ||
               (iVar12 = FUN_141d_2648(*(undefined2 *)(iVar12 + 8),*(undefined2 *)(iVar12 + 10),0x89
                                      ), uVar17 != 0 || iVar12 != 0)) {
              FUN_1d01_0ebf(0x42ea,(char *)s_broad_sword_50ae_43a2 + 5);
            }
            return (int *)0x42ea;
          default:
            goto switchD_1000_5453_caseD_3;
          case (int *)0x4:
            piVar30 = piStack_c + -1;
            uVar34 = 0x1f48;
            local_e = (int *)FUN_1f48_0c1d(local_20,piVar30,0xffff,local_1c);
            uVar16 = (undefined1)((uint)pcVar38 >> 8);
            piStack_c = piVar19;
            if (local_e != (int *)0x0 || piVar19 != (int *)0x0) {
              iVar12 = 0;
              iVar13 = FUN_174e_0573(0x14);
              uVar16 = (undefined1)((uint)iVar12 >> 8);
              if (iVar13 < 7) {
                uVar34 = 0x3f51;
                FUN_3f51_41f9(local_e,piStack_c,1);
                goto switchD_1000_5453_caseD_9;
              }
              uVar34 = 0x3f51;
              FUN_3f51_41f9(local_e,piStack_c,2);
              goto LAB_1f48_0af0;
            }
            uVar32 = 0;
            local_6 = (char *)0x0;
            unaff_SS = piVar19;
            break;
          case (int *)0x5:
            if (*piVar22 != 0x4b50) goto LAB_1000_06a3;
            iVar12 = -1;
            local_10 = pcVar21;
            goto code_r0x0001068a;
          case (int *)0x6:
            piVar19 = DAT_5057_0114;
            if (100 - (int)piVar15 < (int)DAT_5057_0114) {
              piVar19 = (int *)(100 - DAT_5057_000e / (int)piVar22);
            }
            DAT_5057_0114 = piVar19;
            pcVar20 = pcVar38;
            uVar17 = unaff_DI;
            if (DAT_5057_0129 == piVar19) {
              if (((int)piStack_8 < (int)pcVar21) ||
                 (((piVar30 != (int *)0x14b && (piVar30 != (int *)0x147)) &&
                  (piVar30 != (int *)0x14f)))) goto switchD_1000_5453_caseD_8;
              piVar19 = (int *)((int)piVar19 - DAT_5057_000e);
              DAT_5057_0114 = (int *)(uVar32 * 3 + (int)piVar19);
              iVar12 = (int)DAT_5057_0114;
              DAT_5057_0114 = (int *)FUN_141d_150d();
              if (DAT_5057_0129 == DAT_5057_0114) goto switchD_1000_5453_caseD_8;
            }
            FUN_141d_1816(DAT_5057_0114,DAT_5057_0116,0);
switchD_1000_5453_caseD_8:
            piVar8 = (int *)*(undefined4 *)0x1b8;
            pbVar2 = (byte *)CONCAT11((char)((uint)piVar22 >> 8),
                                      (char)piVar22 + (char)((uint)iVar12 >> 8));
            bVar5 = *pbVar2;
            *pbVar2 = (byte)(CONCAT11(CARRY1((byte)((uint)piVar19 >> 8),(&stack0xfffe)[uVar17]),
                                      bVar5) >> 4) | bVar5 << 5;
            return (int *)piVar8;
          case (int *)0x7:
            piRam000505e5 = (int *)CONCAT22(piVar22,(int *)piRam000505e5);
            iRam000505f1 = -1;
            puRam00050601 = &stack0xfffe;
            FUN_1000_0125();
            uVar36 = (undefined2)((ulong)piRam000505e5 >> 0x10);
            piVar15 = (int *)piRam000505e5;
            uVar32 = 0x7fff;
            piVar19 = piVar15;
            goto LAB_1000_0039;
          case (int *)0x8:
            goto switchD_1000_5453_caseD_8;
          case (int *)0x9:
switchD_1000_5453_caseD_9:
            uVar16 = (undefined1)((uint)iVar12 >> 8);
LAB_1f48_0af0:
            uVar32 = uVar32 - 1;
            unaff_SS = piVar19;
            if (uVar32 == 0) {
              uVar36 = (undefined2)((ulong)local_6 >> 0x10);
              puVar33 = (undefined4 *)local_6;
              unaff_SS = (int *)((uint)*(byte *)(puVar33 + 10) % 3);
              uVar34 = 0x1d01;
              FUN_1d01_172c(*(undefined1 *)(puVar33 + 10),*(byte *)(puVar33 + 10) / 3 + 1,
                            *(undefined1 *)((int)puVar33 + 0x2b),*(undefined1 *)(puVar33 + 0xb));
            }
            puVar35 = puStack_14;
            uVar36 = (undefined2)((ulong)local_6 >> 0x10);
            *local_1a = (uint)*(byte *)((int)(undefined4 *)local_6 + 0x2b);
            *(uint *)CONCAT22(puStack_14,local_16) = (uint)*(byte *)((undefined4 *)local_6 + 0xb);
            FUN_1f48_06a3((uint *)local_1a,local_1a._2_2_,local_16,puStack_14);
            if (local_e != (int *)0x0 || piStack_c != (int *)0x0) {
              iVar12 = FUN_174e_0573(10);
              local_e[0x12] = iVar12 + DAT_5057_011e + 1;
              FUN_1af5_1f73(*local_1a,*(uint *)CONCAT22(puStack_14,local_16),local_e,piStack_c);
              iVar12 = (int)(int *)DAT_5057_013f;
              local_a = local_e;
              piStack_8 = piStack_c;
              while (*(int *)CONCAT22(piStack_8,local_a) != 0 || local_a[1] != 0) {
                piVar8 = (int *)CONCAT22(piStack_8,local_a);
                local_a = (int *)*(int **)piVar8;
                piStack_8 = (int *)((ulong)*(int **)piVar8 >> 0x10);
              }
              local_a[1] = (int)DAT_5057_013f._2_2_;
              *(int *)CONCAT22(piStack_8,local_a) = iVar12;
              if ((int *)DAT_5057_013f != (int *)0x0 || DAT_5057_013f._2_2_ != (int *)0x0) {
                uVar34 = (undefined2)((ulong)*(undefined4 *)CONCAT22(piStack_8,local_a) >> 0x10);
                iVar12 = (int)*(undefined4 *)CONCAT22(piStack_8,local_a);
                *(undefined2 *)(iVar12 + 6) = piStack_8;
                *(undefined2 *)(iVar12 + 4) = local_a;
              }
              DAT_5057_013f._2_2_ = piStack_c;
              DAT_5057_013f._0_2_ = local_e;
              if (unaff_SI + 1 < (int)local_1e) {
                return (int *)(unaff_SI + 1);
              }
              return (int *)0x0;
            }
            break;
          case (int *)0xa:
            cVar11 = func_0x000c7002(0x1000);
            *(char *)((int)piVar22 + (int)piVar30) = *(char *)((int)piVar22 + (int)piVar30) + cVar11
            ;
            uVar34 = s__o_perate_Item_door_chest_etc__5057_0284._16_2_;
            s__shift_arrows__move_Map_5057_02a3[0xd] = '\0';
            s__shift_arrows__move_Map_5057_02a3[0xe] = '\0';
            s__o_perate_Item_door_chest_etc__5057_0284[0x1c] = '\0';
            s__o_perate_Item_door_chest_etc__5057_0284[0x1d] = '\0';
            s__o_perate_Item_door_chest_etc__5057_0284[0x1a] = '\0';
            s__o_perate_Item_door_chest_etc__5057_0284[0x1b] = '\0';
            s__shift_arrows__move_Map_5057_02a3[3] = '\0';
            s__shift_arrows__move_Map_5057_02a3[4] = '\0';
            s__shift_arrows__move_Map_5057_02a3[1] = '\0';
            s__shift_arrows__move_Map_5057_02a3[2] = '\0';
            *(undefined2 *)(s__o_perate_Item_door_chest_etc__5057_0284._16_2_ + 0xe) = 0;
            *(undefined2 *)(uVar34 + 0xc) = 0;
            *(undefined2 *)(uVar34 + 0x10) = 0;
            *(undefined2 *)(uVar34 + 0x28) = 0;
            *(undefined2 *)(uVar34 + 0x26) = 0;
            *(undefined2 *)(uVar34 + 0x2a) = 0;
            *(undefined1 *)(uVar34 + 0x16) = 0;
            s__shift_arrows__move_Map_5057_02a3[7] = '\x01';
            s__shift_arrows__move_Map_5057_02a3[8] = '\0';
            s__shift_arrows__move_Map_5057_02a3[5] = '\x01';
            s__shift_arrows__move_Map_5057_02a3[6] = '\0';
            s__INSERT_KEY__center_screen_5057_02bb[10] = '\0';
            s__INSERT_KEY__center_screen_5057_02bb[0xb] = '\0';
            s__INSERT_KEY__center_screen_5057_02bb[6] = '\0';
            s__INSERT_KEY__center_screen_5057_02bb[7] = '\0';
            return (int *)0x1;
          case (int *)0xc:
            piVar22[0x18a] = (int)pcVar38;
            piVar22[0x189] = (int)piVar15;
            return (int *)((int)piVar30 + 1);
          case (int *)0xd:
            return piVar15;
          case (int *)0xe:
            puVar3 = (uint *)((int)piVar22 + (int)piVar30);
            *puVar3 = *puVar3 ^ (uint)piVar15;
            if (0 < (int)*puVar3) {
              piStack_c = (int *)((char *)s_Divide_error_Abnormal_program_te_4fe3_002f + 2);
            }
            local_a = (int *)(pcVar21 + DAT_5057_000e);
            if (99 < (int)local_a) {
              local_a = (int *)&DAT_4fe3_0063;
            }
            local_6 = (char *)CONCAT22(local_6._2_2_,pcVar21);
            iVar12 = 0;
            do {
              piStack_8 = (int *)puVar33;
              if (DAT_5057_000e <= iVar12) {
                DAT_5057_0129 = DAT_5057_0114;
                DAT_5057_012b = DAT_5057_0116;
                if ((int)param_2 != 0) {
                  FUN_4625_0f4d();
                }
                return (int *)0x0;
              }
              iVar13 = 0;
              while( true ) {
                if (DAT_5057_000c <= iVar13) break;
                if (((int)local_a < (int)(char *)local_6) || ((int)piStack_c < (int)piStack_8)) {
LAB_141d_1972:
                  FUN_1000_16bc((iVar12 + 1) * DAT_6194_098b,(iVar13 + 1) * DAT_6194_09a3,
                                DAT_5057_0110,DAT_5057_0112,0);
                }
                else {
                  uVar34 = (undefined2)((ulong)DAT_5057_013b >> 0x10);
                  iVar14 = (int)DAT_5057_013b;
                  cVar11 = *(char *)(iVar14 + (int)(char *)local_6 * 100 + (int)piStack_8 * 2);
                  local_6 = (char *)(ulong)CONCAT12(cVar11,(char *)local_6);
                  if (cVar11 == ' ') {
                    if (*(char *)(iVar14 + ((int)DAT_5057_0129 + iVar12) * 100 +
                                 (DAT_5057_012b + iVar13) * 2) != ' ') goto LAB_141d_1972;
                  }
                  else if ((((99 < (int)DAT_5057_0129 + iVar12) || (0x31 < DAT_5057_012b + iVar13))
                           || (*(char *)(iVar14 + ((int)DAT_5057_0129 + iVar12) * 100 +
                                        (DAT_5057_012b + iVar13) * 2) != cVar11)) ||
                          ((int)param_2 != 0)) {
                    FUN_1000_16bc((iVar12 + 1) * DAT_6194_098b,(iVar13 + 1) * DAT_6194_09a3,
                                  DAT_5057_0110,DAT_5057_0112,0);
                    FUN_1000_11c6((iVar12 + 1) * DAT_6194_098b,(iVar13 + 1) * DAT_6194_09a3);
                    DAT_5057_0060 = local_6._2_1_;
                    FUN_4625_0d4c(0,0x60,(char *)s_broad_sword_50ae_43a2 + 5);
                  }
                }
                piStack_8 = (int *)((int)piStack_8 + 1);
                iVar13 = iVar13 + 1;
              }
              local_6 = (char *)CONCAT22(local_6._2_2_,(char *)local_6 + 1);
              iVar12 = iVar12 + 1;
            } while( true );
          case (int *)0xf:
            (*pcRam00000231)(0x1000,uVar32,piVar30,(char *)s_broad_sword_50ae_43a2 + 5,&stack0xfffe)
            ;
            return piVar22;
          }
          unaff_SI = unaff_SI + -1;
          goto LAB_1000_0089;
        }
        local_1a = (uint *)CONCAT22(param_2._2_2_ - uVar32,(uint *)((int)param_2 - (int)piVar30));
        pcVar20 = (char *)s_long_knife_50ae_43f6 + 6;
        uVar37 = *(undefined4 *)
                  ((int)DAT_50ac_0012 +
                  *(int *)((int)DAT_5057_0108 + (int)piVar30 * 400 + uVar32 * 8 + 4) * 4);
        piStack_8 = (int *)((ulong)uVar37 >> 0x10);
        local_a = (int *)uVar37;
        iVar13 = FUN_141d_2648(local_a,piStack_8,0x45c);
        if ((pcVar20 != (char *)0x0 || iVar13 != 0) && (local_1e == 0)) {
LAB_141d_13fd:
          if ((uint *)local_1a != (uint *)0x0) {
            return (int *)0x0;
          }
          if (local_1a._2_2_ != 0) {
            return (int *)0x0;
          }
          return (int *)0x1;
        }
        pcVar20 = (char *)s_long_knife_50ae_43f6 + 6;
        puVar7 = (undefined4 *)
                 *(undefined4 *)
                  ((int)DAT_50ac_000a +
                  *(int *)((int)DAT_5057_0108 + (int)piVar30 * 400 + uVar32 * 8) * 4);
        while( true ) {
          local_6._0_2_ = (char *)puVar7;
          local_6._2_2_ = (undefined2 *)((ulong)puVar7 >> 0x10);
          local_6 = (char *)puVar7;
          if ((char *)local_6 == (char *)0x0 && local_6._2_2_ == (undefined2 *)0x0) break;
          puVar1 = (undefined2 *)((int)(char *)local_6 + 0x16);
          puVar7 = (undefined4 *)((int)(char *)local_6 + 0x14);
          uVar17 = FUN_141d_2648(*(undefined2 *)puVar7,*puVar1,0x45c);
          uVar17 = (uint)pcVar20 | uVar17;
          pcVar20 = (char *)0x0;
          if (uVar17 != 0) {
            uVar34 = (undefined2)((ulong)local_6 >> 0x10);
            uVar18 = FUN_141d_2648(*(undefined2 *)((undefined4 *)local_6 + 5),
                                   *(undefined2 *)((int)(undefined4 *)local_6 + 0x16),0x55);
            pcVar20 = (char *)(uVar17 | uVar18);
            if ((pcVar20 == (char *)0x0) && (local_1e == 0)) goto LAB_141d_13fd;
          }
          puVar7 = *(undefined4 **)local_6;
        }
        piVar19 = (int *)((uint)piVar30 / 0xa4);
        puVar35 = (undefined4 *)((ulong)DAT_5057_0108 >> 0x10);
        local_20 = *(int *)((int)DAT_5057_0108 + (int)piVar30 * 400 + uVar32 * 8 + 6);
        if (((local_20 == 3) && (local_1e == 0)) || (local_20 == 8)) goto LAB_141d_13fd;
      } while( true );
    }
  }
  return (int *)0x0;
switchD_1000_5453_caseD_3:
  while( true ) {
    FUN_1000_16bc(DAT_6194_0993 * (int)piVar30 + DAT_6194_0993,
                  (int)piVar15 * *(int *)0x9a3 + (DAT_6194_09a9 / 2 + 5) * 4,pcVar38);
    piVar30 = (int *)((int)piVar30 + 1);
    if ((int)(uVar32 + 3) <= (int)piVar30) break;
    piVar15 = (int *)(DAT_5057_000c + 1);
    puVar35 = (undefined4 *)0x6194;
    pcVar38 = DAT_5057_0100;
  }
  return (int *)0x0;
  while (piVar15 = (int *)((int)piVar15 + 1), (char)*piVar19 != (char)piRam000505e5) {
LAB_1000_0039:
    iVar12 = iRam000505f1;
    if (((*piVar19 == 0x3738) && ((char)piVar19[1] == '=')) &&
       (iVar12 = iRam000505f1 + 1, ((byte)((uint)piVar19[1] >> 8) & 0xdf) == 0x59)) {
      iVar12 = iRam000505f1 + 2;
    }
    do {
      iRam000505f1 = iVar12;
      if (uVar32 == 0) break;
      uVar32 = uVar32 - 1;
      piVar8 = piVar19;
      piVar19 = (int *)((int)piVar19 + 1);
      iVar12 = iRam000505f1;
    } while ((char)piRam000505e5 != (char)*piVar8);
    if (uVar32 == 0) goto LAB_1000_00a0;
  }
  piRam000505e5 = (int *)CONCAT22(uVar36,(int *)-(uVar32 | 0x8000));
  uVar16 = 0;
  uRam000505e9 = (int)piVar15 * 4 + 0x10U & 0xfff0;
  puVar28 = &stack0xfffe + -(int)unaff_SS;
  puVar35 = (undefined4 *)0x62ff;
  uVar32 = DAT_62ff_000a;
LAB_1000_0089:
  if (uVar32 < 0x200) {
    uVar32 = 0x200;
    ((char *)s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004 + 6)[0] = '\0';
    ((char *)s_Turbo_C___Copyright__c__1988_Bor_4fe3_0004 + 6)[1] = '\x02';
  }
  uVar36 = CONCAT11(uVar16,4);
  puVar31 = (undefined1 *)((uVar32 >> 4) + 1);
  if (puVar31 <= puVar28) {
    puRam000505f9 = puVar31 + (int)unaff_SS;
    iVar12 = (int)puRam000505f9 - iRam000505eb;
    pcVar6 = (code *)swi(0x21);
    puRam000505fd = puRam000505f9;
    (*pcVar6)();
    iVar13 = unaff_SI << ((byte)uVar36 & 0x1f);
    *(undefined2 *)(iVar13 + -2) = uVar34;
    pcVar6 = pcRam00050ca4;
    puVar23 = (undefined1 *)(iVar13 + -4);
    *(undefined2 *)(iVar13 + -4) = 0xc9;
    (*pcVar6)();
    *(undefined2 *)(puVar23 + -2) = 0x1000;
    puVar24 = puVar23 + -4;
    *(undefined2 *)(puVar23 + -4) = 0xce;
    FUN_1000_3da8();
    *(undefined2 *)(puVar24 + -2) = 0x1000;
    *(undefined2 *)(puVar24 + -4) = 0xd3;
    FUN_1000_3ea6();
    pcVar6 = (code *)swi(0x1a);
    (*pcVar6)();
    uRam000505f3 = extraout_DX_00;
    uRam000505f5 = uVar36;
    *(undefined2 *)(puVar24 + -2) = 0x1000;
    pcVar6 = pcRam00050ca8;
    puVar25 = puVar24 + -4;
    *(undefined2 *)(puVar24 + -4) = 0xe4;
    (*pcVar6)();
    *(undefined2 *)(puVar25 + -2) = uRam000505e3;
    *(undefined2 *)(puVar25 + -4) = ram0x000505e1;
    *(undefined2 *)(puVar25 + -6) = ram0x000505df;
    *(undefined2 *)(puVar25 + -8) = ram0x000505dd;
    *(undefined2 *)(puVar25 + -10) = ram0x000505db;
    *(undefined2 *)(puVar25 + -0xc) = 0x1000;
    puVar26 = puVar25 + -0xe;
    *(undefined2 *)(puVar25 + -0xe) = 0xfd;
    uVar34 = FUN_141d_0003();
    *(undefined2 *)(puVar26 + -2) = uVar34;
    *(undefined2 *)(puVar26 + -4) = 0x141d;
    *(undefined2 *)(puVar26 + -6) = 0x103;
    FUN_4c30_0016();
    *(undefined2 *)(puVar26 + -4) = 0x1000;
    *(undefined2 *)(puVar26 + -6) = 0x10d;
    FUN_1000_0168();
    *(undefined2 *)(puVar26 + -4) = 0x1000;
    pcVar6 = pcRam00000736;
    puVar27 = puVar26 + -6;
    *(undefined2 *)(puVar26 + -6) = 0x112;
    (*pcVar6)();
    pcVar6 = (code *)swi(0x21);
    puVar28 = puVar27;
    (*pcVar6)();
    *(undefined2 *)(puVar28 + -2) = 0x1b9;
    FUN_1000_01a2();
    *(undefined2 *)(puVar28 + -2) = 3;
    *(undefined2 *)(puVar28 + -4) = 0x1000;
    puVar29 = puVar28 + -6;
    *(undefined2 *)(puVar28 + -6) = 0x1c2;
    cVar11 = FUN_1000_0103();
    *(char *)(iVar12 + (int)piVar30) = *(char *)(iVar12 + (int)piVar30) + cVar11;
    *(undefined1 **)(puVar29 + -2) = puVar27;
    *(int **)(puVar29 + -4) = piVar30;
    *(int *)(puVar29 + -6) = iVar13;
    uVar32 = *(uint *)(puVar29 + 2);
    piVar30 = (int *)&DAT_4fe3_040a;
    uRam0000040a = 0;
    do {
      piVar30 = (int *)((int)piVar30 + -1);
      *(char *)piVar30 = (char)((ulong)uVar32 % 10) + '0';
      uVar32 = uVar32 / 10;
    } while (uVar32 != 0);
    return piVar30;
  }
LAB_1000_00a0:
  piVar30 = (int *)FUN_1000_01aa();
  return piVar30;
  while( true ) {
    iVar12 = iVar12 + -1;
    pcVar4 = local_10;
    local_10 = local_10 + 1;
    if (*pcVar4 == '\x1a') break;
code_r0x0001068a:
    if (iVar12 == 0) break;
  }
  if ((local_10[8] == '\0') || (1 < (byte)local_10[10])) {
LAB_1000_06a3:
    piVar30 = (int *)((char *)s_you_must_have_two_potions__5f81_0601 + 0x12);
    s__shift_arrows__move_Map_5057_02a3[0xb] = -0xd;
    s__shift_arrows__move_Map_5057_02a3[0xc] = -1;
  }
  else {
    piStack_c = (int *)(local_10 + 2);
    piStack_8 = (int *)&DAT_4fe3_010f;
    for (local_6._0_2_ = (char *)0x0; (char *)local_6 < 0x14;
        local_6._0_2_ = (char *)((int)(char *)local_6 + 1)) {
      if ((*(int *)(local_10 + 4) == piStack_8[1]) &&
         (*(int *)CONCAT22(puVar33,piStack_c) == *piStack_8)) {
        local_6._2_2_ = (undefined2 *)((int)(char *)local_6 * 0xf + 0x105);
        local_e = (int *)puVar33;
        local_a = (int *)puVar33;
        FUN_1000_0539(local_6._2_2_,(char *)s_broad_sword_50ae_43a2 + 5,
                      *(undefined2 *)((int)(char *)local_6 * 0xf + 0x10d),puVar35);
        local_6._2_2_[1] = 0;
        *local_6._2_2_ = 0;
        uVar37 = FUN_1000_056f(*(undefined2 *)(local_10 + 6),local_10,local_e,pcVar21,puVar33);
        local_6._2_2_[3] = (int)((ulong)uVar37 >> 0x10);
        local_6._2_2_[2] = (int)uVar37;
        local_6._2_2_[4] = 0;
        return (int *)((int)(char *)local_6 + 1);
      }
      piStack_8 = (int *)((int)piStack_8 + 0xf);
    }
    piVar30 = (int *)((char *)s_you_must_have_two_potions__5f81_0601 + 0x14);
    s__shift_arrows__move_Map_5057_02a3._11_2_ =
         (int)(char *)s_you_must_have_two_potions__5f81_0601 + 0x14;
  }
  return piVar30;
}

