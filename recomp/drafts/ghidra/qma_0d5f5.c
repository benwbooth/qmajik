/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1d01_05e5 at 1d01:05e5
 * Census entries: 1511:05E5
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_1d01_05e5(undefined4 param_1)

{
  undefined4 uVar1;
  long lVar2;
  bool bVar3;
  uint uVar4;
  int iVar5;
  undefined2 *puVar6;
  uint extraout_DX;
  uint uVar7;
  uint uVar8;
  int iVar9;
  int *piVar10;
  undefined4 *puVar11;
  undefined2 uVar12;
  undefined2 unaff_SS;
  undefined2 uVar13;
  undefined1 local_1e [10];
  undefined4 local_14;
  int local_10;
  undefined2 local_e;
  undefined4 local_c;
  undefined2 local_8;
  undefined1 local_6 [4];
  
  uVar13 = 0x4fe3;
  FUN_1000_41b7(0x42da,(char *)s_long_knife_50ae_43f6 + 8,local_6,unaff_SS);
  bVar3 = false;
  DAT_50ae_42ea = 0;
  uVar12 = (undefined2)((ulong)param_1 >> 0x10);
  iVar9 = (int)param_1;
  uVar7 = extraout_DX;
  uVar4 = FUN_141d_2648(*(undefined2 *)(iVar9 + 0x14),*(undefined2 *)(iVar9 + 0x16),0x8012,uVar13);
  local_c = (undefined4 *)CONCAT22(uVar7,uVar4);
  uVar7 = uVar7 | uVar4;
  if (uVar7 != 0) {
    FUN_2bbc_14ca(0x42ea,(char *)s_long_knife_50ae_43f6 + 8,(char *)s_morning_star_50ae_44d8 + 5,
                  (char *)s_long_knife_50ae_43f6 + 8);
  }
  local_c._0_2_ =
       (undefined4 *)
       FUN_141d_2648(*(undefined2 *)(iVar9 + 0x14),*(undefined2 *)(iVar9 + 0x16),0x95,uVar13);
  uVar4 = uVar7 | (uint)(undefined4 *)local_c;
  local_c._2_2_ = uVar7;
  if (uVar4 == 0) {
    iVar5 = FUN_141d_2648(*(undefined2 *)(iVar9 + 0x14),*(undefined2 *)(iVar9 + 0x16),10,uVar13);
    local_c = (undefined4 *)CONCAT22(uVar4,iVar5);
    if ((iVar5 != 0 || uVar4 != 0) && (*(int *)(iVar5 + 0x12) != 1)) {
      iVar5 = FUN_174e_0573(0x3c);
      if (iVar5 < 0x15) {
        FUN_2bbc_14ca(0x42ea,(char *)s_long_knife_50ae_43f6 + 8,0x5198,
                      (char *)s_long_knife_50ae_43f6 + 8);
      }
      else {
        iVar5 = FUN_174e_0573(0x3c);
        if (iVar5 < 0x15) {
          FUN_2bbc_14ca(0x42ea,(char *)s_long_knife_50ae_43f6 + 8,
                        (char *)s_mace_of_crushing_50ae_44ea + 9,(char *)s_long_knife_50ae_43f6 + 8)
          ;
        }
        else {
          FUN_2bbc_14ca(0x42ea,(char *)s_long_knife_50ae_43f6 + 8,(char *)s_staff_50ae_44fb + 3,
                        (char *)s_long_knife_50ae_43f6 + 8);
        }
      }
      uVar13 = FUN_4d8a_0097(*(undefined2 *)((int)local_c + 0x12),local_1e);
      FUN_2bbc_14ca(0x42ea,(char *)s_long_knife_50ae_43f6 + 8,uVar13,uVar4);
      FUN_2bbc_150a(0x42ea,(char *)s_long_knife_50ae_43f6 + 8);
      bVar3 = true;
    }
    uVar7 = FUN_141d_2648(*(undefined2 *)(iVar9 + 0x14),*(undefined2 *)(iVar9 + 0x16),0x94);
    local_c = (undefined4 *)CONCAT22(uVar4,uVar7);
    uVar8 = uVar4 | uVar7;
    if (uVar8 == 0) {
      uVar7 = FUN_141d_2648(*(undefined2 *)(iVar9 + 0x14),*(undefined2 *)(iVar9 + 0x16),0x8e);
      local_c = (undefined4 *)CONCAT22(uVar8,uVar7);
      uVar8 = uVar8 | uVar7;
      if (uVar8 != 0) {
        FUN_2bbc_14ca(0x42ea,(char *)s_long_knife_50ae_43f6 + 8,(char *)s_arrow_50ae_4506 + 2,
                      (char *)s_long_knife_50ae_43f6 + 8);
      }
      uVar7 = FUN_141d_2648(*(undefined2 *)(iVar9 + 0x14),*(undefined2 *)(iVar9 + 0x16),4);
      local_c = (undefined4 *)CONCAT22(uVar8,uVar7);
      uVar4 = uVar8 | uVar7;
      if (uVar4 != 0) {
        iVar5 = 5;
        piVar10 = (int *)0x81b;
        do {
          if (*(int *)(uVar7 + 0x12) == *piVar10) {
                    /* WARNING: Could not recover jumptable at 0x0001d827. Too many branches */
                    /* WARNING: Treating indirect jump as call */
            uVar12 = (*(code *)piVar10[5])();
            return uVar12;
          }
          piVar10 = piVar10 + 1;
          iVar5 = iVar5 + -1;
        } while (iVar5 != 0);
      }
      uVar13 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
      local_c._0_2_ =
           (undefined4 *)
           FUN_141d_2648(*(undefined2 *)((int)_DAT_5057_0143 + 8),
                         *(undefined2 *)((int)_DAT_5057_0143 + 10),0xa8);
      uVar7 = uVar4 | (uint)(undefined4 *)local_c;
      if ((uVar7 != 0) && (*(int *)(iVar9 + 8) <= *(int *)((int)(undefined4 *)local_c + 0x12))) {
        *(uint *)(iVar9 + 0x10) = *(uint *)(iVar9 + 0x10) | 2;
      }
      if (*(int *)(iVar9 + 8) < (int)(*(byte *)((int)DAT_5057_0135 + 0x28) - 7)) {
        *(uint *)(iVar9 + 0x10) = *(uint *)(iVar9 + 0x10) | 2;
      }
      local_c._2_2_ = uVar4;
      if (((*(uint *)(iVar9 + 0x10) & 2) == 0) || ((*(uint *)(iVar9 + 0x10) & 8) == 0)) {
        uVar1 = *(undefined4 *)((uint)*(byte *)(iVar9 + 0x13) * 4 + 0x4187);
        local_e = (undefined2)((ulong)uVar1 >> 0x10);
        local_10 = (int)uVar1 + (uint)*(byte *)(iVar9 + 0x12) * 0xb;
        uVar13 = (undefined2)((ulong)*(undefined4 *)(local_10 + 5) >> 0x10);
        uVar4 = 0;
        puVar11 = (undefined4 *)
                  ((int)*(undefined4 *)(local_10 + 5) + (uint)*(byte *)(iVar9 + 0xf) * 0x21);
        local_14 = (undefined4 *)CONCAT22(uVar13,puVar11);
        uVar1 = *puVar11;
        FUN_2bbc_14ca(0x42ea,(char *)s_long_knife_50ae_43f6 + 8,0x5196,
                      (char *)s_long_knife_50ae_43f6 + 8);
        FUN_2bbc_14ca(0x42ea,(char *)s_long_knife_50ae_43f6 + 8,(int)uVar1,
                      (int)((ulong)uVar1 >> 0x10));
        if (bVar3) {
          FUN_2bbc_14ca(0x42ea,(char *)s_long_knife_50ae_43f6 + 8,0x4541,
                        (char *)s_long_knife_50ae_43f6 + 8);
        }
      }
      else {
        puVar11 = (undefined4 *)
                  FUN_141d_2648(*(undefined2 *)(iVar9 + 0x14),*(undefined2 *)(iVar9 + 0x16),0x1c);
        local_c = (undefined4 *)CONCAT22(uVar7,puVar11);
        while( true ) {
          if ((undefined4 *)local_c == (undefined4 *)0x0 && local_c._2_2_ == 0) break;
          lVar2 = (ulong)*(uint *)((int)(undefined4 *)local_c + 0xe) * 0x21;
          uVar7 = (uint)((ulong)lVar2 >> 0x10);
          uVar1 = *(undefined4 *)((int)lVar2 + 5);
          FUN_2bbc_14ca(0x42ea,(char *)s_long_knife_50ae_43f6 + 8,(int)uVar1,
                        (int)((ulong)uVar1 >> 0x10));
          local_c = (undefined4 *)*local_c;
          iVar5 = (int)((ulong)local_c >> 0x10);
          if ((int)local_c != 0 || iVar5 != 0) {
            puVar11 = (undefined4 *)FUN_141d_2648((int)local_c,iVar5,0x1c);
            local_c = (undefined4 *)CONCAT22(uVar7,puVar11);
          }
        }
        puVar6 = (undefined2 *)
                 FUN_141d_2648(*(undefined2 *)(iVar9 + 0x14),*(undefined2 *)(iVar9 + 0x16),0x8d);
        local_c = (undefined4 *)CONCAT22(uVar7,puVar6);
        uVar4 = uVar7 | (uint)puVar6;
        if (uVar4 == 0) {
          uVar1 = *(undefined4 *)((uint)*(byte *)(iVar9 + 0x13) * 4 + 0x4187);
          local_e = (undefined2)((ulong)uVar1 >> 0x10);
          local_10 = (int)uVar1 + (uint)*(byte *)(iVar9 + 0x12) * 0xb;
          uVar7 = 0;
          local_14 = (undefined4 *)
                     CONCAT22((int)((ulong)*(undefined4 *)(local_10 + 5) >> 0x10),
                              (undefined4 *)
                              ((int)*(undefined4 *)(local_10 + 5) +
                              (uint)*(byte *)(iVar9 + 0xf) * 0x21));
          FUN_2bbc_14ca(0x42ea,(char *)s_long_knife_50ae_43f6 + 8,0x5196,
                        (char *)s_long_knife_50ae_43f6 + 8);
          FUN_2bbc_14ca(0x42ea,(char *)s_long_knife_50ae_43f6 + 8,*(undefined2 *)local_14,
                        *(undefined2 *)((int)(undefined4 *)local_14 + 2));
        }
        else {
          uVar13 = FUN_1f48_03c0(iVar9,uVar12,puVar6,uVar7);
          uVar7 = uVar4;
          FUN_2bbc_14ca(0x42ea,(char *)s_long_knife_50ae_43f6 + 8,0x5196,
                        (char *)s_long_knife_50ae_43f6 + 8);
          FUN_2bbc_14ca(0x42ea,(char *)s_long_knife_50ae_43f6 + 8,uVar13,uVar4);
        }
        if (bVar3) {
          FUN_2bbc_14ca(0x42ea,(char *)s_long_knife_50ae_43f6 + 8,0x4541,
                        (char *)s_long_knife_50ae_43f6 + 8);
        }
        if ((*(uint *)(iVar9 + 0x10) & 0x200) != 0) {
          iVar5 = 0;
          puVar6 = (undefined2 *)
                   FUN_141d_2648(*(undefined2 *)(iVar9 + 0x14),*(undefined2 *)(iVar9 + 0x16),0x9b);
          local_c = (undefined4 *)CONCAT22(uVar7,puVar6);
          while( true ) {
            if ((undefined4 *)local_c == (undefined4 *)0x0 && local_c._2_2_ == 0) break;
            iVar5 = iVar5 + *(int *)((int)(undefined4 *)local_c + 0x12);
            puVar6 = (undefined2 *)
                     FUN_141d_2648(*(undefined2 *)local_c,
                                   *(undefined2 *)((int)(undefined4 *)local_c + 2),0x9b);
            local_c = (undefined4 *)CONCAT22(uVar7,puVar6);
          }
          if (iVar5 < 0) {
            FUN_2bbc_14ca(0x42ea,(char *)s_long_knife_50ae_43f6 + 8,0x5196,
                          (char *)s_long_knife_50ae_43f6 + 8);
          }
          else {
            FUN_2bbc_14ca(0x42ea,(char *)s_long_knife_50ae_43f6 + 8,
                          (char *)s_pair_of_moccocins_50ae_4531 + 1,
                          (char *)s_long_knife_50ae_43f6 + 8);
          }
          uVar13 = FUN_4d8a_0097(iVar5,local_1e);
          FUN_2bbc_14ca(0x42ea,(char *)s_long_knife_50ae_43f6 + 8,uVar13,uVar7);
        }
        if ((*(uint *)(iVar9 + 0x10) & 0x100) != 0) {
          iVar5 = 0;
          puVar6 = (undefined2 *)
                   FUN_141d_2693(*(undefined2 *)(iVar9 + 0x14),*(undefined2 *)(iVar9 + 0x16),0x408);
          local_c = (undefined4 *)CONCAT22(uVar7,puVar6);
          while( true ) {
            if ((undefined4 *)local_c == (undefined4 *)0x0 && local_c._2_2_ == 0) break;
            iVar5 = iVar5 + *(int *)((int)(undefined4 *)local_c + 0x12);
            puVar6 = (undefined2 *)
                     FUN_141d_2693(*(undefined2 *)local_c,
                                   *(undefined2 *)((int)(undefined4 *)local_c + 2),0x408);
            local_c = (undefined4 *)CONCAT22(uVar7,puVar6);
          }
          if (iVar5 < 0) {
            FUN_2bbc_14ca(0x42ea,(char *)s_long_knife_50ae_43f6 + 8,0x5196,
                          (char *)s_long_knife_50ae_43f6 + 8);
          }
          else {
            FUN_2bbc_14ca(0x42ea,(char *)s_long_knife_50ae_43f6 + 8,
                          (char *)s_pair_of_moccocins_50ae_4531 + 1,
                          (char *)s_long_knife_50ae_43f6 + 8);
          }
          uVar13 = FUN_4d8a_0097(iVar5,local_1e);
          FUN_2bbc_14ca(0x42ea,(char *)s_long_knife_50ae_43f6 + 8,uVar13,uVar7);
          iVar5 = 0;
          puVar6 = (undefined2 *)
                   FUN_141d_2693(*(undefined2 *)(iVar9 + 0x14),*(undefined2 *)(iVar9 + 0x16),0x409);
          local_c = (undefined4 *)CONCAT22(uVar7,puVar6);
          while( true ) {
            if ((undefined4 *)local_c == (undefined4 *)0x0 && local_c._2_2_ == 0) break;
            iVar5 = iVar5 + *(int *)((int)(undefined4 *)local_c + 0x12);
            puVar6 = (undefined2 *)
                     FUN_141d_2693(*(undefined2 *)local_c,
                                   *(undefined2 *)((int)(undefined4 *)local_c + 2),0x409);
            local_c = (undefined4 *)CONCAT22(uVar7,puVar6);
          }
          if (iVar5 < 0) {
            FUN_2bbc_14ca(0x42ea,(char *)s_long_knife_50ae_43f6 + 8,0x5196,
                          (char *)s_long_knife_50ae_43f6 + 8);
          }
          else {
            FUN_2bbc_14ca(0x42ea,(char *)s_long_knife_50ae_43f6 + 8,
                          (char *)s_pair_of_moccocins_50ae_4531 + 1,
                          (char *)s_long_knife_50ae_43f6 + 8);
          }
          uVar13 = FUN_4d8a_0097(iVar5,local_1e);
          FUN_2bbc_14ca(0x42ea,(char *)s_long_knife_50ae_43f6 + 8,uVar13,uVar7);
        }
        puVar11 = (undefined4 *)
                  FUN_141d_2648(*(undefined2 *)(iVar9 + 0x14),*(undefined2 *)(iVar9 + 0x16),0x2d);
        local_c = (undefined4 *)CONCAT22(uVar7,puVar11);
        bVar3 = true;
        while( true ) {
          if ((undefined4 *)local_c == (undefined4 *)0x0 && local_c._2_2_ == 0) break;
          if (bVar3) {
            FUN_2bbc_14ca(0x42ea,(char *)s_long_knife_50ae_43f6 + 8,local_6);
            bVar3 = false;
            if ((undefined4 *)local_c != (undefined4 *)0x0 || local_c._2_2_ != 0) {
              FUN_2bbc_14ca(0x42ea,(char *)s_long_knife_50ae_43f6 + 8,
                            (char *)s_pair_of_moccocins_50ae_4531 + 4,
                            (char *)s_long_knife_50ae_43f6 + 8);
              local_8 = *(undefined2 *)(iVar9 + 8);
              FUN_4f4a_0043(local_1e);
              FUN_2bbc_14ca(0x42ea,(char *)s_long_knife_50ae_43f6 + 8,local_1e);
            }
          }
          else {
            FUN_2bbc_14ca(0x42ea,(char *)s_long_knife_50ae_43f6 + 8,
                          (char *)s_pair_of_moccocins_50ae_4531 + 10,
                          (char *)s_long_knife_50ae_43f6 + 8);
          }
          lVar2 = (ulong)*(uint *)((int)(undefined4 *)local_c + 0xe) * 0x21;
          uVar7 = (uint)((ulong)lVar2 >> 0x10);
          iVar5 = (int)lVar2;
          FUN_2bbc_14ca(0x42ea,(char *)s_long_knife_50ae_43f6 + 8,*(undefined2 *)(iVar5 + 5),
                        *(undefined2 *)(iVar5 + 7));
          local_c = (undefined4 *)*local_c;
          iVar5 = (int)((ulong)local_c >> 0x10);
          if ((int)local_c != 0 || iVar5 != 0) {
            puVar11 = (undefined4 *)FUN_141d_2648((int)local_c,iVar5,0x2d);
            local_c = (undefined4 *)CONCAT22(uVar7,puVar11);
          }
        }
        local_c._0_2_ =
             (undefined4 *)
             FUN_141d_2648(*(undefined2 *)(iVar9 + 0x14),*(undefined2 *)(iVar9 + 0x16),0xc);
        uVar4 = uVar7 | (uint)(undefined4 *)local_c;
        local_c._2_2_ = uVar7;
        if (uVar4 != 0) {
          FUN_2bbc_14ca(0x42ea,(char *)s_long_knife_50ae_43f6 + 8,
                        (char *)s_pair_of_moccocins_50ae_4531 + 0xc,
                        (char *)s_long_knife_50ae_43f6 + 8);
          uVar13 = FUN_4d8a_0097(*(undefined2 *)((int)(undefined4 *)local_c + 0x12),local_1e);
          FUN_2bbc_14ca(0x42ea,(char *)s_long_knife_50ae_43f6 + 8,uVar13,uVar4);
          FUN_2bbc_14ca(0x42ea,(char *)s_long_knife_50ae_43f6 + 8,
                        (char *)s_morning_star_50ae_44d8 + 3,(char *)s_long_knife_50ae_43f6 + 8);
        }
      }
      if ((*(uint *)(iVar9 + 0x10) & 4) != 0) {
        FUN_2bbc_14ca(0x42ea,(char *)s_long_knife_50ae_43f6 + 8,
                      (char *)s_pair_of_moccocins_50ae_4531 + 0xf,(char *)s_long_knife_50ae_43f6 + 8
                     );
      }
      uVar12 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
      iVar9 = (int)_DAT_5057_0143;
      if (((*(byte *)(iVar9 + 0x2d) & 0x10) != 0) ||
         (iVar9 = FUN_141d_2648(*(undefined2 *)(iVar9 + 8),*(undefined2 *)(iVar9 + 10),0x89),
         uVar4 != 0 || iVar9 != 0)) {
        FUN_1d01_0ebf(0x42ea,(char *)s_long_knife_50ae_43f6 + 8);
      }
    }
    else {
      uVar1 = *(undefined4 *)(*(int *)(uVar7 + 0x12) * 4 + 0x423a);
      FUN_2bbc_14ca(0x42ea,(char *)s_long_knife_50ae_43f6 + 8,(int)uVar1,(int)((ulong)uVar1 >> 0x10)
                   );
    }
  }
  else {
    FUN_2bbc_14ca(0x42ea,(char *)s_long_knife_50ae_43f6 + 8,0x5196,
                  (char *)s_long_knife_50ae_43f6 + 8);
    iVar9 = *(int *)((int)(undefined4 *)local_c + 0x12) * 4;
    FUN_2bbc_14ca(0x42ea,(char *)s_long_knife_50ae_43f6 + 8,*(undefined2 *)(iVar9 + 0x423a),
                  *(undefined2 *)(iVar9 + 0x423c));
  }
  return 0x42ea;
}

