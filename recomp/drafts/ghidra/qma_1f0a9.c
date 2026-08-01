/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_2de8_1229 at 2de8:1229
 * Census entries: 25F8:1229
 */


undefined2 __cdecl16far FUN_2de8_1229(undefined4 param_1,undefined4 param_2)

{
  uint *puVar1;
  byte bVar2;
  uint uVar3;
  uint uVar4;
  int iVar5;
  undefined2 *puVar6;
  int iVar7;
  int iVar8;
  int *piVar9;
  uint uVar10;
  undefined2 uVar11;
  undefined2 uVar12;
  undefined2 unaff_SS;
  uint *local_16;
  uint *local_12;
  uint local_a [3];
  undefined2 local_4;
  
  local_a[0] = 0;
  local_a[1] = 0;
  _local_16 = (uint *)CONCAT22(unaff_SS,local_a);
  puVar1 = local_a + 1;
  _local_12 = (uint *)CONCAT22(unaff_SS,puVar1);
  iVar7 = FUN_227b_17aa((int)param_1,param_1._2_2_,local_a,unaff_SS,puVar1,unaff_SS,0x4fe3);
  if (iVar7 == 0) {
    if ((DAT_5057_0145 == param_1._2_2_) && (DAT_5057_0143 == (int)param_1)) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x25f1,(char *)s_sprig_of_poison_ivy_50ae_4fe8 + 0xd);
    }
LAB_2de8_138f:
    local_4 = 0;
  }
  else {
    iVar7 = FUN_3bd6_2296((int)param_1,param_1._2_2_,0x41b,
                          *(undefined1 *)((int)*(undefined4 *)((int)param_1 + 0x14) + 9));
    iVar7 = iVar7 * 10 + (uint)*(byte *)((int)param_1 + 0x28) * 5;
    if (iVar7 < 10) {
      iVar7 = 10;
    }
    uVar11 = (undefined2)((ulong)param_2 >> 0x10);
    iVar8 = (int)param_2;
    local_a[2] = (uint)*(byte *)((*(uint *)(iVar8 + 8) & 0x7fff) * 0x21 + 4);
    uVar10 = *(uint *)(iVar8 + 8) & 0x7fff;
    uVar3 = *_local_16;
    bVar2 = *(byte *)((int)param_1 + 0x2c);
    uVar4 = *_local_12;
    *_local_16 = (uint)*(byte *)((int)param_1 + 0x2b);
    *_local_12 = (uint)bVar2;
    if ((DAT_5057_0145 == param_1._2_2_) && (DAT_5057_0143 == (int)param_1)) {
      FUN_2de8_38f5(local_a,unaff_SS,puVar1,unaff_SS,uVar3,uVar4,iVar7,local_a[2],0);
    }
    else {
      iVar7 = FUN_2de8_38f5(local_a,unaff_SS,puVar1,unaff_SS,uVar3,uVar4,iVar7,local_a[2],0);
      if (iVar7 == 0) goto LAB_2de8_138f;
    }
    uVar3 = *_local_16;
    uVar4 = *_local_12;
    local_4 = 0;
    if (*(int *)(uVar10 * 0x21 + 0x11) != 0) {
      uVar12 = (undefined2)((ulong)DAT_50ac_000e >> 0x10);
      piVar9 = (int *)((int)DAT_50ac_000e +
                      *(int *)((int)DAT_5057_0108 + uVar3 * 400 + uVar4 * 8 + 2) * 4);
      iVar7 = piVar9[1];
      iVar5 = *piVar9;
      if (iVar7 != 0 || iVar5 != 0) {
        puVar6 = (undefined2 *)(*(int *)(uVar10 * 0x21 + 0x11) * 4 + 0x16d1);
        local_4 = (*(code *)*puVar6)(0x2de8,iVar5,iVar7,iVar8,uVar11);
      }
    }
    if (*(int *)(uVar10 * 0x21 + 0xf) != 0) {
      uVar12 = (undefined2)((ulong)DAT_50ac_000a >> 0x10);
      piVar9 = (int *)((int)DAT_50ac_000a +
                      *(int *)((int)DAT_5057_0108 + uVar3 * 400 + uVar4 * 8) * 4);
      iVar7 = piVar9[1];
      iVar5 = *piVar9;
      if (iVar7 != 0 || iVar5 != 0) {
        puVar6 = (undefined2 *)(*(int *)(uVar10 * 0x21 + 0xf) * 4 + 0x16d1);
        local_4 = (*(code *)*puVar6)(0x2de8,iVar5,iVar7,iVar8,uVar11);
      }
    }
    if (*(int *)(uVar10 * 0x21 + 0x13) != 0) {
      puVar6 = (undefined2 *)(*(int *)(uVar10 * 0x21 + 0x13) * 4 + 0x16d1);
      local_4 = (*(code *)*puVar6)(0x2de8,iVar8,uVar11,uVar3,uVar4);
    }
    if (((*(byte *)((int)param_1 + 0x2d) & 0x80) == 0) &&
       ((DAT_5057_0145 != param_1._2_2_ || (DAT_5057_0143 != (int)param_1)))) {
      iVar7 = FUN_3bd6_2237((int)param_1,param_1._2_2_);
      *(int *)((int)param_1 + 0x24) = *(int *)((int)param_1 + 0x24) + iVar7;
      local_4 = 1;
    }
  }
  return local_4;
}

