/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1f48_2f7b at 1f48:2f7b
 * Census entries: 1758:2F7B
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far
FUN_1f48_2f7b(undefined2 param_1,undefined2 param_2,int param_3,int param_4,int param_5,int param_6)

{
  undefined4 *puVar1;
  undefined4 *puVar2;
  int iVar3;
  int in_DX;
  int *piVar4;
  undefined2 *puVar5;
  undefined4 *puVar6;
  int iVar7;
  undefined2 uVar8;
  undefined2 uVar9;
  undefined2 uVar10;
  undefined2 unaff_SS;
  int *local_1a;
  int *local_16;
  int local_12;
  int local_10;
  undefined4 uStack_e;
  undefined4 local_a;
  int iStack_6;
  int iStack_4;
  
  _local_1a = (int *)CONCAT22(unaff_SS,&local_12);
  _local_16 = (int *)CONCAT22(unaff_SS,&local_10);
  local_12 = param_5;
  local_10 = param_6;
  if (param_4 < 0) {
    param_4 = 0;
    puVar1 = DAT_5057_013f;
    while( true ) {
      local_a._0_2_ = (undefined4 *)puVar1;
      local_a._2_2_ = (int)((ulong)puVar1 >> 0x10);
      if ((undefined4 *)local_a == (undefined4 *)0x0 && local_a._2_2_ == 0) break;
      param_4 = param_4 + 1;
      puVar1 = (undefined4 *)*puVar1;
    }
    param_4 = 0x32 - param_4;
    if (param_3 / 6 < param_4) {
      param_4 = param_3 / 6;
    }
    if (param_4 < 1) {
      return 0;
    }
    in_DX = DAT_5057_0135._2_2_;
    local_a = puVar1;
    if ((DAT_5057_0135._2_2_ == DAT_5057_0145) && ((int)DAT_5057_0135 == DAT_5057_0143)) {
      FUN_2bbc_048e(0x1f48,DAT_5057_0143,DAT_5057_0145,&local_12,unaff_SS,&local_10,unaff_SS,0x4fe3)
      ;
      uVar8 = (undefined2)((ulong)DAT_5057_0108 >> 0x10);
      uVar9 = (undefined2)((ulong)DAT_50ac_000e >> 0x10);
      piVar4 = (int *)((int)DAT_50ac_000e +
                      *(int *)((int)DAT_5057_0108 + *_local_1a * 400 + *_local_16 * 8 + 2) * 4);
      if (*piVar4 == 0 && piVar4[1] == 0) {
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b(0x43e5,(char *)s_crow_feather_50ae_4919 + 0xc);
      }
      puVar5 = (undefined2 *)
               ((int)DAT_50ac_000e +
               *(int *)((int)DAT_5057_0108 + *_local_1a * 400 + *_local_16 * 8 + 2) * 4);
      in_DX = puVar5[1];
      uVar8 = *puVar5;
      uVar9 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
      iVar7 = (int)_DAT_5057_0143;
      *(int *)(iVar7 + 0x12) = in_DX;
      *(undefined2 *)(iVar7 + 0x10) = uVar8;
    }
  }
  else {
  }
  for (iVar7 = 0; iVar7 < param_4; iVar7 = iVar7 + 1) {
    puVar2 = (undefined4 *)FUN_1f48_0c1d(param_1,param_2,0xffff,param_3);
    uStack_e = (undefined4 *)CONCAT22(in_DX,puVar2);
    if (puVar2 != (undefined4 *)0x0 || in_DX != 0) {
      iVar3 = FUN_174e_0573(100);
      if ((iVar3 < 0x33) &&
         (uVar8 = (undefined2)((ulong)uStack_e >> 0x10),
         iStack_6 = FUN_141d_2648(*(undefined2 *)((undefined4 *)uStack_e + 2),
                                  *(undefined2 *)((int)(undefined4 *)uStack_e + 10),0x8095),
         iStack_4 = in_DX, in_DX != 0 || iStack_6 != 0)) {
        FUN_141d_2a22((undefined4 *)uStack_e,uStack_e._2_2_,iStack_6,in_DX);
      }
      FUN_4625_1249(0xd);
      FUN_3f51_41f9((undefined4 *)uStack_e,uStack_e._2_2_,1);
      uVar9 = (undefined2)((ulong)uStack_e >> 0x10);
      puVar2 = (undefined4 *)uStack_e;
      *(int *)(puVar2 + 9) = DAT_5057_011e + 2;
      uVar10 = (undefined2)((ulong)DAT_5057_0135 >> 0x10);
      uVar8 = *(undefined2 *)((int)DAT_5057_0135 + 0x10);
      *(undefined2 *)((int)puVar2 + 0x12) = *(undefined2 *)((int)DAT_5057_0135 + 0x12);
      *(undefined2 *)(puVar2 + 4) = uVar8;
      func_0x0002fb23(0x3f51,&local_12,unaff_SS,&local_10,unaff_SS);
      iVar3 = DAT_5057_013f._2_2_;
      puVar2 = (undefined4 *)DAT_5057_013f;
      in_DX = (int)((ulong)uStack_e >> 0x10);
      puVar6 = (undefined4 *)uStack_e;
      *(int *)((int)puVar6 + 2) = DAT_5057_013f._2_2_;
      *(undefined4 **)uStack_e = puVar2;
      if ((undefined4 *)DAT_5057_013f != (undefined4 *)0x0 || iVar3 != 0) {
        uVar8 = (undefined2)((ulong)*uStack_e >> 0x10);
        iVar3 = (int)*uStack_e;
        *(int *)(iVar3 + 6) = in_DX;
        *(undefined2 *)(iVar3 + 4) = puVar6;
      }
      DAT_5057_013f = uStack_e;
      FUN_1af5_1f73(*_local_1a,*_local_16,puVar6,in_DX);
    }
  }
  return 1;
}

