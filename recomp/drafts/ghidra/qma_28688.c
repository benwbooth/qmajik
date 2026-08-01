/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3844_0248 at 3844:0248
 * Census entries: 3054:0248
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_3844_0248(undefined4 param_1)

{
  char *pcVar1;
  uint uVar2;
  int iVar3;
  uint uVar4;
  uint in_DX;
  int iVar5;
  int *piVar6;
  char *pcVar7;
  undefined2 uVar8;
  undefined2 uVar9;
  undefined2 uVar10;
  uint local_10;
  uint local_e;
  int local_c;
  undefined2 uStack_a;
  undefined2 local_8;
  int local_6;
  int local_4;
  
  uVar10 = 0x4fe3;
  uVar8 = (undefined2)((ulong)param_1 >> 0x10);
  iVar5 = (int)param_1;
  if (((*(byte *)(iVar5 + 0x30) & 0x20) == 0) && ((*(byte *)(iVar5 + 0x30) & 0x10) == 0)) {
    uVar2 = FUN_141d_2648(*(undefined2 *)(iVar5 + 8),*(undefined2 *)(iVar5 + 10),0x97,0x4fe3);
    in_DX = in_DX | uVar2;
    if (in_DX == 0) {
      iVar3 = FUN_141d_2648(*(undefined2 *)(iVar5 + 8),*(undefined2 *)(iVar5 + 10),0x89,uVar10);
      if (in_DX == 0 && iVar3 == 0) {
        local_4 = FUN_141d_097d((uint)*(byte *)((int)*(undefined4 *)(iVar5 + 0x10) + 0x2b) -
                                (uint)*(byte *)(iVar5 + 0x2b),
                                (uint)*(byte *)((int)*(undefined4 *)(iVar5 + 0x10) + 0x2c) -
                                (uint)*(byte *)(iVar5 + 0x2c));
      }
      else {
        do {
          local_4 = FUN_174e_0573(9);
        } while (local_4 == 5);
      }
      uVar10 = (undefined2)((ulong)DAT_5057_0108 >> 0x10);
      pcVar7 = (char *)s_long_knife_50ae_43f6 + 6;
      uVar9 = (undefined2)((ulong)DAT_50ac_000e >> 0x10);
      piVar6 = (int *)((int)DAT_50ac_000e +
                      *(int *)((int)DAT_5057_0108 +
                               ((uint)*(byte *)(iVar5 + 0x2b) + *(int *)(local_4 * 2 + 0x24)) * 400
                               + ((uint)*(byte *)(iVar5 + 0x2c) + *(int *)(local_4 * 2 + 0x10)) * 8
                              + 2) * 4);
      if (*piVar6 != 0 || piVar6[1] != 0) {
        piVar6 = (int *)((int)DAT_50ac_000e +
                        *(int *)((int)DAT_5057_0108 +
                                 ((uint)*(byte *)(iVar5 + 0x2b) + *(int *)(local_4 * 2 + 0x24)) *
                                 400 + ((uint)*(byte *)(iVar5 + 0x2c) + *(int *)(local_4 * 2 + 0x10)
                                       ) * 8 + 2) * 4);
        pcVar7 = (char *)piVar6[1];
        if ((pcVar7 != DAT_5057_0145) || (*piVar6 != DAT_5057_0143)) goto LAB_3844_03e4;
      }
      uVar2 = FUN_141d_0ea1(*(undefined1 *)(DAT_5057_0143 + 0x2b),
                            *(undefined1 *)(DAT_5057_0143 + 0x2c),*(undefined1 *)(iVar5 + 0x2b),
                            *(undefined1 *)(iVar5 + 0x2c));
      uVar2 = (uint)pcVar7 | uVar2;
      if (uVar2 != 0) {
        FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x125,0x5ff0);
        uVar10 = FUN_1f48_005f(iVar5,uVar8);
        FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uVar10,uVar2);
        if (((char *)*(int *)(iVar5 + 0x12) == DAT_5057_0145) &&
           (*(int *)(iVar5 + 0x10) == DAT_5057_0143)) {
          FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x12a,0x5ff0);
        }
        else {
          FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x13d,0x5ff0);
        }
        FUN_4625_1249(6);
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
      }
      iVar3 = FUN_3bd6_2296(iVar5,uVar8,0x406,
                            *(undefined1 *)((int)*(undefined4 *)(iVar5 + 0x14) + 6));
      uVar2 = iVar3 / 3;
      iVar3 = FUN_174e_0573(0x14);
      if (iVar3 < 3) {
        FUN_141d_2521(iVar5,uVar8,0x97,0,0xffff,0x406,0);
      }
      uVar4 = FUN_174e_0573(100);
      iVar3 = FUN_3bd6_2296(iVar5,uVar8,0x41e,
                            *(undefined1 *)((int)*(undefined4 *)(iVar5 + 0x14) + 7));
      if (iVar3 * 2 < (int)uVar4) {
        iVar3 = FUN_174e_0573(100);
        if (iVar3 < 0x33) {
          uVar2 = uVar2 - 1;
        }
        else {
          uVar2 = uVar2 - 2;
        }
      }
      pcVar1 = (char *)((ulong)uVar4 << 0x10);
      if (*(byte *)(iVar5 + 0x2a) < 0x14) {
        pcVar1 = (char *)((ulong)uVar2 * 0x14);
        pcVar7 = (char *)pcVar1 + 0x14;
      }
      else if (*(byte *)(iVar5 + 0x2a) < 0x32) {
        pcVar1 = (char *)((ulong)uVar2 * 0x14);
        pcVar7 = (char *)pcVar1;
      }
      else if (*(byte *)(iVar5 + 0x2a) < 100) {
        pcVar1 = (char *)((ulong)uVar2 * 0x14);
        pcVar7 = (char *)s_you_must_have_two_potions__5f81_0601 + 0xb + (int)(char *)pcVar1;
      }
      else if (*(byte *)(iVar5 + 0x2a) < 0xaf) {
        pcVar1 = (char *)((ulong)uVar2 * 0x14);
        pcVar7 = (char *)s_it_was_not_blind__5f81_05ef + 9 + (int)(char *)pcVar1;
      }
      else if (*(byte *)(iVar5 + 0x2a) < 0xfa) {
        pcVar1 = (char *)((ulong)uVar2 * 0x14);
        pcVar7 = (char *)s_you_were_not_blind__5f81_05db + 9 + (int)(char *)pcVar1;
      }
      else {
        pcVar7 = (char *)0x0;
      }
      uVar10 = (undefined2)((ulong)pcVar1 >> 0x10);
      local_c = FUN_141d_2521(iVar5,uVar8,0xb,0,pcVar7,0,0);
      *(uint *)(local_c + 0xc) = *(uint *)(local_c + 0xc) | 1;
      iVar3 = (int)pcVar7 % 0x28;
      uStack_a = uVar10;
      FUN_3bd6_1b84(*(undefined1 *)(iVar5 + 0x2b),*(undefined1 *)(iVar5 + 0x2c),&local_10);
      local_8 = FUN_31b3_00f9(0x3f,0,local_10 << 8 | local_e,0,0);
      local_6 = iVar3;
      FUN_31b3_01cb(local_c,uStack_a,local_8,iVar3);
      local_10 = (uint)*(byte *)(iVar5 + 0x2b);
      local_e = (uint)*(byte *)(iVar5 + 0x2c);
      FUN_3f51_3481(iVar5,uVar8,local_c,uStack_a);
      iVar3 = FUN_3bd6_2237(iVar5,uVar8);
      *(int *)(iVar5 + 0x24) = *(int *)(iVar5 + 0x24) + iVar3;
    }
    else {
      FUN_3844_0008(iVar5,uVar8);
    }
    uVar8 = 1;
  }
  else {
LAB_3844_03e4:
    uVar8 = 0;
  }
  return uVar8;
}

