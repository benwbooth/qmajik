/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_2de8_36d8 at 2de8:36d8
 * Census entries: 25F8:36D8
 */


undefined2 __cdecl16far FUN_2de8_36d8(undefined4 param_1,undefined4 *param_2)

{
  uint *puVar1;
  byte bVar2;
  uint uVar3;
  uint uVar4;
  int iVar5;
  undefined2 uVar6;
  undefined2 unaff_SS;
  uint *local_14;
  uint *local_10;
  uint local_8 [2];
  undefined1 local_3;
  
  local_8[0] = 0;
  local_8[1] = 0;
  _local_14 = (uint *)CONCAT22(unaff_SS,local_8);
  puVar1 = local_8 + 1;
  _local_10 = (uint *)CONCAT22(unaff_SS,puVar1);
  iVar5 = FUN_227b_17aa((int)param_1,param_1._2_2_,local_8,unaff_SS,puVar1,unaff_SS,0x4fe3);
  if (iVar5 == 0) {
    if ((DAT_5057_0145 == param_1._2_2_) && (DAT_5057_0143 == (int)param_1)) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x25f1,(char *)s_sprig_of_poison_ivy_50ae_4fe8 + 0xd);
    }
LAB_2de8_382b:
    uVar6 = 0;
  }
  else {
    iVar5 = FUN_3bd6_2296((int)param_1,param_1._2_2_,0x41b,
                          *(undefined1 *)((int)*(undefined4 *)((int)param_1 + 0x14) + 9));
    iVar5 = iVar5 * 10 + (uint)*(byte *)((int)param_1 + 0x28) * 5;
    if (iVar5 < 10) {
      iVar5 = 10;
    }
    local_3 = *(undefined1 *)((*(uint *)((undefined4 *)param_2 + 2) & 0x7fff) * 0x21 + 4);
    uVar3 = *_local_14;
    bVar2 = *(byte *)((int)param_1 + 0x2c);
    uVar4 = *_local_10;
    *_local_14 = (uint)*(byte *)((int)param_1 + 0x2b);
    *_local_10 = (uint)bVar2;
    if ((DAT_5057_0145 == param_1._2_2_) && (DAT_5057_0143 == (int)param_1)) {
      FUN_2de8_38f5(local_8,unaff_SS,puVar1,unaff_SS,uVar3,uVar4,iVar5,local_3,0);
    }
    else {
      iVar5 = FUN_2de8_38f5(local_8,unaff_SS,puVar1,unaff_SS,uVar3,uVar4,iVar5,local_3,0);
      if (iVar5 == 0) goto LAB_2de8_382b;
    }
    uVar3 = *_local_14;
    uVar4 = *_local_10;
    DAT_5ca5_19e1 = uVar3;
    DAT_5ca5_19e3 = uVar4;
    while( true ) {
      if (((undefined4 *)param_2 == (undefined4 *)0x0 && param_2._2_2_ == 0) ||
         (FUN_2de8_2e6e((undefined4 *)param_2,param_2._2_2_,
                        *(int *)((int)(undefined4 *)param_2 + 0x12) /
                        (int)(uint)*(byte *)((*(uint *)((undefined4 *)param_2 + 2) & 0x7fff) * 0x21
                                            + 3),uVar3,uVar4),
         (*(uint *)((undefined4 *)param_2 + 3) & 2) == 0)) break;
      param_2 = (undefined4 *)*param_2;
    }
    if ((DAT_5057_0145 != param_1._2_2_) || (DAT_5057_0143 != (int)param_1)) {
      iVar5 = FUN_3bd6_2237((int)param_1,param_1._2_2_);
      *(int *)((int)param_1 + 0x24) = *(int *)((int)param_1 + 0x24) + iVar5;
    }
    uVar6 = 1;
  }
  return uVar6;
}

