/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_2de8_1533 at 2de8:1533
 * Census entries: 25F8:1533
 */


undefined2 FUN_2de8_1533(undefined2 param_1,undefined4 param_2,undefined4 param_3)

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
  uint local_a [2];
  undefined1 local_5;
  undefined2 uStack_4;
  
  local_a[0] = 0;
  local_a[1] = 0;
  _local_14 = (uint *)CONCAT22(unaff_SS,local_a);
  puVar1 = local_a + 1;
  _local_10 = (uint *)CONCAT22(unaff_SS,puVar1);
  iVar5 = FUN_227b_17aa((int)param_2,param_2._2_2_,local_a,unaff_SS,puVar1,unaff_SS,0x4fe3);
  if (iVar5 == 0) {
    if ((DAT_5057_0145 == param_2._2_2_) && (DAT_5057_0143 == (int)param_2)) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x25f1,(char *)s_sprig_of_poison_ivy_50ae_4fe8 + 0xd);
    }
    uStack_4 = 0;
  }
  else {
    iVar5 = FUN_3bd6_2296((int)param_2,param_2._2_2_,0x41b,
                          *(undefined1 *)((int)*(undefined4 *)((int)param_2 + 0x14) + 9));
    iVar5 = iVar5 * 10 + (uint)*(byte *)((int)param_2 + 0x28) * 5;
    if (iVar5 < 10) {
      iVar5 = 10;
    }
    uVar6 = (undefined2)((ulong)param_3 >> 0x10);
    local_5 = *(undefined1 *)((*(uint *)((int)param_3 + 8) & 0x7fff) * 0x21 + 4);
    uVar3 = *_local_14;
    bVar2 = *(byte *)((int)param_2 + 0x2c);
    uVar4 = *_local_10;
    *_local_14 = (uint)*(byte *)((int)param_2 + 0x2b);
    *_local_10 = (uint)bVar2;
    uStack_4 = FUN_2de8_16b1((int)param_3,uVar6,local_a,unaff_SS,puVar1,unaff_SS,uVar3,uVar4,iVar5,
                             local_5,1);
    if (((*(byte *)((int)param_2 + 0x2d) & 0x80) == 0) &&
       ((DAT_5057_0145 != param_2._2_2_ || (DAT_5057_0143 != (int)param_2)))) {
      iVar5 = FUN_3bd6_2237((int)param_2,param_2._2_2_);
      *(int *)((int)param_2 + 0x24) = *(int *)((int)param_2 + 0x24) + iVar5;
      uStack_4 = 1;
    }
  }
  return uStack_4;
}

