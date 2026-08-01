/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_354c_0755 at 354c:0755
 * Census entries: 2D5C:0755
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_354c_0755(undefined4 param_1,undefined4 param_2)

{
  int iVar1;
  uint uVar2;
  undefined2 uVar3;
  int in_DX;
  uint uVar4;
  uint uVar5;
  int iVar6;
  undefined2 uVar7;
  undefined2 local_12;
  undefined2 local_10;
  undefined2 *local_e;
  
  local_e = &local_12;
  local_10 = 0;
  local_12 = 0;
  uVar7 = (undefined2)((ulong)param_1 >> 0x10);
  iVar6 = (int)param_1;
  iVar1 = FUN_141d_2648(*(undefined2 *)(iVar6 + 8),*(undefined2 *)(iVar6 + 10),0x89,0x4fe3);
  if ((in_DX == 0 && iVar1 == 0) ||
     (iVar1 = FUN_3844_06c1(iVar6,uVar7,(int)param_2,param_2._2_2_), iVar1 != 0)) {
    if ((int)(((uint)*(byte *)(iVar6 + 0x2b) -
              (uint)*(byte *)((int)*(undefined4 *)(iVar6 + 0xc) + 0x2b)) *
              ((uint)*(byte *)(iVar6 + 0x2b) -
              (uint)*(byte *)((int)*(undefined4 *)(iVar6 + 0xc) + 0x2b)) +
             ((uint)*(byte *)(iVar6 + 0x2c) -
             (uint)*(byte *)((int)*(undefined4 *)(iVar6 + 0xc) + 0x2c)) *
             ((uint)*(byte *)(iVar6 + 0x2c) -
             (uint)*(byte *)((int)*(undefined4 *)(iVar6 + 0xc) + 0x2c))) < 0xe2) {
      if ((*(byte *)(iVar6 + 0x2d) & 1) != 0) {
        uVar2 = *(uint *)(iVar6 + 0x12);
        uVar5 = *(uint *)(iVar6 + 0x10);
        uVar4 = uVar2 | uVar5;
        if (uVar4 != 0) {
          FUN_1f48_23af(iVar6,uVar7);
          if ((*(byte *)(uVar5 + 0x2d) & 0x80) != 0) {
            *(undefined2 *)(iVar6 + 0x12) = 0;
            *(undefined2 *)(iVar6 + 0x10) = 0;
          }
          if (*(int *)(iVar6 + 0x10) != 0 || *(int *)(iVar6 + 0x12) != 0) {
            return 1;
          }
          uVar3 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
          uVar2 = FUN_141d_0ea1(*(undefined1 *)((int)_DAT_5057_0143 + 0x2b),
                                *(undefined1 *)((int)_DAT_5057_0143 + 0x2c),
                                *(undefined1 *)(iVar6 + 0x2b),*(undefined1 *)(iVar6 + 0x2c));
          uVar4 = uVar4 | uVar2;
          if (uVar4 == 0) {
            return 1;
          }
          if (*(byte *)((int)*(undefined4 *)(iVar6 + 0x14) + 9) < 10) {
            return 1;
          }
          uVar7 = FUN_1f48_005f(iVar6,uVar7);
          FUN_4f4a_0043(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0xeb,0x5f81,uVar7
                        ,uVar4);
                    /* WARNING: Subroutine does not return */
          FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
        }
        uVar2 = (uint)*(byte *)((int)*(undefined4 *)(iVar6 + 0xc) + 0x2b) -
                (uint)*(byte *)(iVar6 + 0x2b);
        uVar5 = (int)uVar2 >> 0xf;
        if ((*(int *)((int)param_2 + 0x12) < (int)((uVar2 ^ uVar5) - uVar5)) ||
           (uVar2 = (uint)*(byte *)((int)*(undefined4 *)(iVar6 + 0xc) + 0x2c) -
                    (uint)*(byte *)(iVar6 + 0x2c), uVar5 = (int)uVar2 >> 0xf,
           *(int *)((int)param_2 + 0x12) < (int)((uVar2 ^ uVar5) - uVar5))) {
          uVar3 = FUN_141d_097d((uint)*(byte *)((int)*(undefined4 *)(iVar6 + 0xc) + 0x2b) -
                                (uint)*(byte *)(iVar6 + 0x2b),
                                (uint)*(byte *)((int)*(undefined4 *)(iVar6 + 0xc) + 0x2c) -
                                (uint)*(byte *)(iVar6 + 0x2c));
        }
        else {
          uVar2 = (uint)*(byte *)((int)*(undefined4 *)(iVar6 + 0xc) + 0x2b) -
                  (uint)*(byte *)(iVar6 + 0x2b);
          uVar5 = (int)uVar2 >> 0xf;
          if ((*(int *)((int)param_2 + 0x12) <= (int)((uVar2 ^ uVar5) - uVar5)) &&
             (uVar2 = (uint)*(byte *)((int)*(undefined4 *)(iVar6 + 0xc) + 0x2c) -
                      (uint)*(byte *)(iVar6 + 0x2c), uVar5 = (int)uVar2 >> 0xf,
             *(int *)((int)param_2 + 0x12) <= (int)((uVar2 ^ uVar5) - uVar5))) goto LAB_354c_0b10;
          uVar3 = FUN_141d_097d((uint)*(byte *)(iVar6 + 0x2b) -
                                (uint)*(byte *)((int)*(undefined4 *)(iVar6 + 0xc) + 0x2b),
                                (uint)*(byte *)(iVar6 + 0x2c) -
                                (uint)*(byte *)((int)*(undefined4 *)(iVar6 + 0xc) + 0x2c));
        }
        FUN_3844_0cde(iVar6,uVar7,uVar3);
        return 1;
      }
    }
    else {
      FUN_354c_0624(iVar6,uVar7,(int)param_2,param_2._2_2_);
    }
  }
LAB_354c_0b10:
  FUN_3844_0008(iVar6,uVar7);
  return 1;
}

