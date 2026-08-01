/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3bd6_323a at 3bd6:323a
 * Census entries: 33E6:323A
 */


undefined2 __cdecl16far FUN_3bd6_323a(undefined4 param_1,undefined4 param_2)

{
  int *piVar1;
  char *pcVar2;
  char *pcVar3;
  int iVar4;
  undefined2 uVar5;
  undefined2 unaff_SS;
  uint local_14;
  uint local_12;
  char *local_10;
  int local_e;
  undefined2 uStack_c;
  undefined2 local_a;
  int local_8;
  undefined2 local_6;
  int local_4;
  
  if ((DAT_5057_0145 == param_1._2_2_) && (DAT_5057_0143 == (int)param_1)) {
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(0x2c1,0x60a4);
  }
  uVar5 = (undefined2)((ulong)param_2 >> 0x10);
  iVar4 = *(int *)((int)param_2 + 0x12);
  local_4 = FUN_3bd6_14fc((int)param_1,param_1._2_2_,0x1d,0x4fe3);
  if ((DAT_5057_0145 != param_1._2_2_) || (DAT_5057_0143 != (int)param_1)) {
    local_4 = local_4 * 3;
  }
  if (0x5a < local_4) {
    local_4 = 0x5a;
  }
  iVar4 = iVar4 - (iVar4 * local_4) / 100;
  if (iVar4 < 0) {
    iVar4 = 0;
  }
  piVar1 = (int *)((int)*(undefined4 *)((int)param_1 + 0x14) + 0x10);
  *piVar1 = *piVar1 - iVar4;
  if ((*(byte *)((int)param_1 + 0x2d) & 4) == 0) {
    if (*(int *)((int)*(undefined4 *)((int)param_1 + 0x14) + 0x10) < 0) {
      FUN_1f48_1a4b((int)param_1,param_1._2_2_);
      uVar5 = 1;
    }
    else {
      iVar4 = *(int *)((int)param_2 + 0x12);
      local_10 = (char *)(iVar4 / 4);
      pcVar2 = (char *)CONCAT22(iVar4 % 4,local_10);
      if (*(byte *)((int)param_1 + 0x2a) < 0x14) {
        pcVar2 = (char *)(ZEXT24(local_10) * 0x14);
        pcVar3 = (char *)pcVar2 + 0x14;
      }
      else if (*(byte *)((int)param_1 + 0x2a) < 0x32) {
        pcVar2 = (char *)(ZEXT24(local_10) * 0x14);
        pcVar3 = (char *)pcVar2;
      }
      else if (*(byte *)((int)param_1 + 0x2a) < 100) {
        pcVar2 = (char *)(ZEXT24(local_10) * 0x14);
        pcVar3 = (char *)s_you_must_have_two_potions__5f81_0601 + 0xb + (int)(char *)pcVar2;
      }
      else if (*(byte *)((int)param_1 + 0x2a) < 0xaf) {
        pcVar2 = (char *)(ZEXT24(local_10) * 0x14);
        pcVar3 = (char *)s_it_was_not_blind__5f81_05ef + 9 + (int)(char *)pcVar2;
      }
      else if (*(byte *)((int)param_1 + 0x2a) < 0xfa) {
        pcVar2 = (char *)(ZEXT24(local_10) * 0x14);
        pcVar3 = (char *)s_you_were_not_blind__5f81_05db + 9 + (int)(char *)pcVar2;
      }
      else {
        pcVar3 = (char *)0x0;
      }
      uVar5 = (undefined2)((ulong)pcVar2 >> 0x10);
      if (0 < (int)pcVar3) {
        local_e = FUN_141d_2521((int)param_1,param_1._2_2_,0xb,0,pcVar3,0,0);
        *(uint *)(local_e + 0xc) = *(uint *)(local_e + 0xc) | 1;
        uStack_c = uVar5;
        local_6 = FUN_141d_097d((uint)*(byte *)((int)param_1 + 0x2b) - DAT_5ca5_19e1,
                                (uint)*(byte *)((int)param_1 + 0x2c) - DAT_5ca5_19e3);
        iVar4 = (int)pcVar3 % 10;
        FUN_3bd6_1b84(*(undefined1 *)((int)param_1 + 0x2b),*(undefined1 *)((int)param_1 + 0x2c),
                      &local_14,unaff_SS,&local_12,unaff_SS,(int)pcVar3 / 10,local_6);
        local_a = FUN_31b3_00f9(0x3f,0,local_14 << 8 | local_12,0,0);
        local_8 = iVar4;
        FUN_31b3_01cb(local_e,uStack_c,local_a,iVar4);
        local_14 = (uint)*(byte *)((int)param_1 + 0x2b);
        local_12 = (uint)*(byte *)((int)param_1 + 0x2c);
        if ((DAT_5057_0145 == param_1._2_2_) && (DAT_5057_0143 == (int)param_1)) {
          if ((*(byte *)((int)param_1 + 0x2b) != local_14) &&
             (*(byte *)((int)param_1 + 0x2c) != local_12)) {
                    /* WARNING: Subroutine does not return */
            FUN_174e_030b(0x2d9,0x60a4);
          }
                    /* WARNING: Subroutine does not return */
          FUN_174e_030b(0x304,0x60a4);
        }
        FUN_3f51_3481((int)param_1,param_1._2_2_,local_e,uStack_c);
      }
      uVar5 = 0;
    }
    return uVar5;
  }
  FUN_3f51_41f9((int)param_1,param_1._2_2_,1);
                    /* WARNING: Subroutine does not return */
  FUN_174e_030b(0x28d,0x60a4);
}

