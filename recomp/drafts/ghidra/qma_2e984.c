/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3bd6_2c24 at 3bd6:2c24
 * Census entries: 33E6:2C24
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_3bd6_2c24(undefined4 param_1,int param_2,int param_3)

{
  byte *pbVar1;
  undefined4 uVar2;
  uint uVar3;
  int iVar4;
  int iVar5;
  char *pcVar6;
  int iVar7;
  undefined2 uVar8;
  undefined4 local_c;
  
  uVar8 = 0x4fe3;
  iVar5 = *(int *)((int)param_1 + 0x12);
  pcVar6 = (char *)s_long_knife_50ae_43f6 + 6;
  local_c = (undefined4 *)
            *(undefined4 *)
             ((int)DAT_50ac_000a + *(int *)((int)DAT_5057_0108 + param_2 * 400 + param_3 * 8) * 4);
  do {
    if ((undefined4 *)local_c == (undefined4 *)0x0 && local_c._2_2_ == 0) {
      return 0;
    }
    if ((*(uint *)((undefined4 *)local_c + 4) & 0x10) == 0) {
      uVar3 = FUN_141d_2648(*(undefined2 *)((undefined4 *)local_c + 5),
                            *(undefined2 *)((int)(undefined4 *)local_c + 0x16),0x56,uVar8);
      pcVar6 = (char *)((uint)pcVar6 | uVar3);
      if (pcVar6 == (char *)0x0) {
        iVar7 = (uint)*(byte *)((int)(undefined4 *)local_c + 0x13) * 4;
        if (((char *)*(int *)(iVar7 + 0x4189) == (char *)s_long_knife_50ae_43f6 + 8) &&
           (*(int *)(iVar7 + 0x4187) + (uint)*(byte *)((int)(undefined4 *)local_c + 0x12) * 0xb ==
            0x40f8)) {
          return 0;
        }
        iVar7 = (uint)*(byte *)((int)(undefined4 *)local_c + 0x13) * 4;
        if (((char *)*(int *)(iVar7 + 0x4189) == (char *)s_long_knife_50ae_43f6 + 8) &&
           (*(int *)(iVar7 + 0x4187) + (uint)*(byte *)((int)(undefined4 *)local_c + 0x12) * 0xb ==
            0x4103)) {
          return 0;
        }
        iVar7 = (uint)*(byte *)((int)(undefined4 *)local_c + 0x13) * 4;
        if (((char *)*(int *)(iVar7 + 0x4189) == (char *)s_long_knife_50ae_43f6 + 8) &&
           (*(int *)(iVar7 + 0x4187) + (uint)*(byte *)((int)(undefined4 *)local_c + 0x12) * 0xb ==
            0x412f)) {
          return 0;
        }
        iVar7 = (uint)*(byte *)((int)(undefined4 *)local_c + 0x13) * 4;
        pcVar6 = (char *)s_long_knife_50ae_43f6 + 8;
        if (((char *)*(int *)(iVar7 + 0x4189) == (char *)s_long_knife_50ae_43f6 + 8) &&
           (*(int *)(iVar7 + 0x4187) + (uint)*(byte *)((int)(undefined4 *)local_c + 0x12) * 0xb ==
            0x410e)) {
          return 0;
        }
        iVar7 = FUN_141d_2648(*(undefined2 *)((undefined4 *)local_c + 5),
                              *(undefined2 *)((int)(undefined4 *)local_c + 0x16),0x55,uVar8);
        if (pcVar6 != (char *)0x0 || iVar7 != 0) {
          iVar4 = FUN_174e_0573(100);
          if (iVar5 * 5 <= iVar4) {
            return 0;
          }
          FUN_141d_2ce5((undefined4 *)local_c,local_c._2_2_,iVar7,pcVar6);
        }
        uVar2 = *(undefined4 *)((uint)*(byte *)((int)(undefined4 *)local_c + 0x13) * 4 + 0x4187);
        *(undefined1 *)((int)DAT_5057_013b + param_2 * 100 + param_3 * 2) =
             *(undefined1 *)((int)uVar2 + (uint)*(byte *)((int)(undefined4 *)local_c + 0x12) * 0xb);
        pbVar1 = (byte *)((int)DAT_5057_013b + param_2 * 100 + param_3 * 2 + 1);
        *pbVar1 = *pbVar1 | 1;
        iVar5 = FUN_141d_1a33(param_2,param_3);
        uVar8 = (undefined2)((ulong)DAT_5057_013b >> 0x10);
        if (iVar5 == 0) {
          pbVar1 = (byte *)((int)DAT_5057_013b + param_2 * 100 + param_3 * 2 + 1);
          *pbVar1 = *pbVar1 | 1;
          return 0;
        }
        _DAT_5057_0060 =
             CONCAT11(DAT_5057_0060_1,
                      *(undefined1 *)((int)DAT_5057_013b + param_2 * 100 + param_3 * 2));
        FUN_31b3_0229(_DAT_5057_0060,param_2,param_3);
        FUN_4625_0e55(0,((param_2 - DAT_5057_0114) + 1) * DAT_6194_098b,
                      ((param_3 - DAT_5057_0116) + 1) * DAT_6194_09a3,0x60,
                      (char *)s_broad_sword_50ae_43a2 + 5);
        return 0;
      }
    }
    while( true ) {
      iVar7 = (int)((ulong)local_c >> 0x10);
      if ((*(uint *)((undefined4 *)local_c + 4) & 1) == 0) break;
      local_c = (undefined4 *)*local_c;
    }
    if ((undefined4 *)local_c != (undefined4 *)0x0 || iVar7 != 0) {
      local_c = (undefined4 *)*local_c;
    }
  } while( true );
}

