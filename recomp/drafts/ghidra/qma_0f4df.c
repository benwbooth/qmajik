/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1f48_005f at 1f48:005f
 * Census entries: 1758:005F
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_1f48_005f(undefined4 param_1)

{
  undefined4 uVar1;
  undefined2 *puVar2;
  uint uVar3;
  undefined4 *puVar4;
  undefined2 *puVar5;
  uint in_DX;
  uint uVar6;
  int iVar7;
  undefined2 uVar8;
  undefined2 uVar9;
  undefined4 local_6;
  
  uVar9 = 0x4fe3;
  uVar8 = (undefined2)((ulong)param_1 >> 0x10);
  iVar7 = (int)param_1;
  uVar3 = FUN_141d_2648(*(undefined2 *)(iVar7 + 8),*(undefined2 *)(iVar7 + 10),0x95,0x4fe3);
  uVar6 = in_DX | uVar3;
  if (uVar6 == 0) {
    uVar3 = FUN_141d_2648(*(undefined2 *)(iVar7 + 8),*(undefined2 *)(iVar7 + 10),0x43d,uVar9);
    uVar6 = uVar6 | uVar3;
    if (uVar6 == 0) {
      FUN_2bbc_1498(0x42ea,(char *)s_long_knife_50ae_43f6 + 8,0x3641,
                    (char *)s_crow_feather_50ae_4919 + 0xc);
      puVar4 = (undefined4 *)
               FUN_141d_2648(*(undefined2 *)(iVar7 + 8),*(undefined2 *)(iVar7 + 10),0x1c,uVar9);
      local_6 = (undefined4 *)CONCAT22(uVar6,puVar4);
      while ((undefined4 *)local_6 != (undefined4 *)0x0 || local_6._2_2_ != 0) {
        uVar1 = *(undefined4 *)((uint)*(byte *)(iVar7 + 0x27) * 0xc + 0x3144);
        if (*(int *)((int)(undefined4 *)local_6 + 0x12) == 0x1b) {
          puVar2 = (undefined2 *)((ulong)*(uint *)((int)(undefined4 *)local_6 + 0x12) * 5);
          uVar9 = (undefined2)((ulong)puVar2 >> 0x10);
          puVar5 = (undefined2 *)puVar2;
          FUN_2bbc_14ca(0x42ea,(char *)s_long_knife_50ae_43f6 + 8,*puVar5,puVar5[1]);
        }
        else {
          uVar1 = *(undefined4 *)((int)uVar1 + (uint)*(byte *)(iVar7 + 0x26) * 0x32 + 4);
          puVar2 = (undefined2 *)
                   ((ulong)*(uint *)((int)uVar1 + *(int *)((int)(undefined4 *)local_6 + 0x12) * 2) *
                   5);
          uVar9 = (undefined2)((ulong)puVar2 >> 0x10);
          puVar5 = (undefined2 *)puVar2;
          FUN_2bbc_14ca(0x42ea,(char *)s_long_knife_50ae_43f6 + 8,*puVar5,puVar5[1]);
        }
        FUN_2bbc_14ca(0x42ea,(char *)s_long_knife_50ae_43f6 + 8,0x3b52,
                      (char *)s_crow_feather_50ae_4919 + 0xc);
        puVar4 = (undefined4 *)FUN_141d_2648((int)*local_6,(int)((ulong)*local_6 >> 0x10),0x1c);
        local_6 = (undefined4 *)CONCAT22(uVar9,puVar4);
      }
      uVar1 = *(undefined4 *)((uint)*(byte *)(iVar7 + 0x27) * 0xc + 0x3144);
      uVar9 = (undefined2)((ulong)uVar1 >> 0x10);
      uVar3 = 0;
      puVar5 = (undefined2 *)((int)uVar1 + (uint)*(byte *)(iVar7 + 0x26) * 0x32);
      FUN_2bbc_14ca(0x42ea,(char *)s_long_knife_50ae_43f6 + 8,*puVar5,puVar5[1]);
      if ((int)DAT_5057_0135 != 0 || DAT_5057_0135._2_2_ != 0) {
        uVar6 = FUN_141d_2648(*(undefined2 *)((int)DAT_5057_0135 + 8),
                              *(undefined2 *)((int)DAT_5057_0135 + 10),0x39);
        uVar3 = uVar3 | uVar6;
        if (uVar3 != 0) {
          FUN_2bbc_14ca(0x42ea,(char *)s_long_knife_50ae_43f6 + 8,0x41d7,
                        (char *)s_crow_feather_50ae_4919 + 0xc);
          uVar8 = FUN_1f48_0006(iVar7,uVar8);
          FUN_2bbc_14ca(0x42ea,(char *)s_long_knife_50ae_43f6 + 8,uVar8,uVar3);
        }
      }
      if ((DAT_5057_0143 != 0 || DAT_5057_0145 != 0) &&
         ((*(byte *)(DAT_5057_0143 + 0x2d) & 0x10) != 0)) {
        FUN_1d01_0ebf(0x42ea,(char *)s_long_knife_50ae_43f6 + 8);
      }
    }
    else {
      uVar8 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
      iVar7 = FUN_141d_2648(*(undefined2 *)((int)_DAT_5057_0143 + 8),
                            *(undefined2 *)((int)_DAT_5057_0143 + 10),0x39,uVar9);
      if (uVar6 != 0 || iVar7 != 0) {
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b(0x41b9,(char *)s_crow_feather_50ae_4919 + 0xc);
      }
      FUN_2bbc_1498(0x42ea,(char *)s_long_knife_50ae_43f6 + 8,0x3ee9,
                    (char *)s_crow_feather_50ae_4919 + 0xc);
    }
  }
  else {
    iVar7 = *(int *)(uVar3 + 0x12) * 4;
    FUN_2bbc_1498(0x42ea,(char *)s_long_knife_50ae_43f6 + 8,*(undefined2 *)(iVar7 + 0x423a),
                  *(undefined2 *)(iVar7 + 0x423c));
  }
  return 0x42ea;
}

