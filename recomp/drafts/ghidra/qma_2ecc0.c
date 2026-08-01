/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3bd6_2f60 at 3bd6:2f60
 * Census entries: 33E6:2F60
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_3bd6_2f60(undefined2 param_1,undefined2 param_2,int param_3,int param_4)

{
  byte *pbVar1;
  undefined4 *puVar2;
  undefined4 *puVar3;
  undefined4 uVar4;
  int iVar5;
  undefined2 uVar6;
  undefined4 *local_a;
  int iStack_8;
  undefined4 *local_6;
  int iStack_4;
  
  puVar2 = (undefined4 *)
           *(undefined4 *)
            ((int)DAT_50ac_000a + *(int *)((int)DAT_5057_0108 + param_3 * 400 + param_4 * 8) * 4);
  do {
    local_a = (undefined4 *)puVar2;
    iStack_8 = (int)((ulong)puVar2 >> 0x10);
    if (local_a == (undefined4 *)0x0 && iStack_8 == 0) {
      return 0;
    }
    iVar5 = (uint)*(byte *)((int)local_a + 0x13) * 4;
    if ((((((char *)*(int *)(iVar5 + 0x4189) != (char *)s_long_knife_50ae_43f6 + 8) ||
          (*(int *)(iVar5 + 0x4187) + (uint)*(byte *)((int)local_a + 0x12) * 0xb != 0x40f8)) &&
         ((iVar5 = (uint)*(byte *)((int)local_a + 0x13) * 4,
          (char *)*(int *)(iVar5 + 0x4189) != (char *)s_long_knife_50ae_43f6 + 8 ||
          (*(int *)(iVar5 + 0x4187) + (uint)*(byte *)((int)local_a + 0x12) * 0xb != 0x4103)))) &&
        ((iVar5 = (uint)*(byte *)((int)local_a + 0x13) * 4,
         (char *)*(int *)(iVar5 + 0x4189) != (char *)s_long_knife_50ae_43f6 + 8 ||
         (*(int *)(iVar5 + 0x4187) + (uint)*(byte *)((int)local_a + 0x12) * 0xb != 0x410e)))) &&
       ((iVar5 = (uint)*(byte *)((int)local_a + 0x13) * 4,
        (char *)*(int *)(iVar5 + 0x4189) != (char *)s_long_knife_50ae_43f6 + 8 ||
        (*(int *)(iVar5 + 0x4187) + (uint)*(byte *)((int)local_a + 0x12) * 0xb != 0x4171)))) {
      puVar3 = (undefined4 *)local_a[5];
      while( true ) {
        local_6 = (undefined4 *)puVar3;
        iStack_4 = (int)((ulong)puVar3 >> 0x10);
        if (local_6 == (undefined4 *)0x0 && iStack_4 == 0) break;
        if ((*(uint *)(local_6 + 2) & 0x8000) != 0) {
          uVar4 = *(undefined4 *)((uint)*(byte *)((int)local_a + 0x13) * 4 + 0x4187);
          *(undefined1 *)((int)DAT_5057_013b + param_3 * 100 + param_4 * 2) =
               *(undefined1 *)((int)uVar4 + (uint)*(byte *)((int)local_a + 0x12) * 0xb);
          pbVar1 = (byte *)((int)DAT_5057_013b + param_3 * 100 + param_4 * 2 + 1);
          *pbVar1 = *pbVar1 | 1;
          iVar5 = FUN_141d_1a33(param_3,param_4,0x4fe3);
          uVar6 = (undefined2)((ulong)DAT_5057_013b >> 0x10);
          if (iVar5 == 0) {
            pbVar1 = (byte *)((int)DAT_5057_013b + param_3 * 100 + param_4 * 2 + 1);
            *pbVar1 = *pbVar1 | 1;
            return 0;
          }
          _DAT_5057_0060 =
               CONCAT11(DAT_5057_0060_1,
                        *(undefined1 *)((int)DAT_5057_013b + param_3 * 100 + param_4 * 2));
          FUN_31b3_0229(_DAT_5057_0060,param_3,param_4);
          FUN_4625_0e55(DAT_6194_0999,((param_3 - DAT_5057_0114) + 1) * DAT_6194_098b,
                        ((param_4 - DAT_5057_0116) + 1) * DAT_6194_09a3,0x60,
                        (char *)s_broad_sword_50ae_43a2 + 5);
          return 0;
        }
        puVar3 = (undefined4 *)*puVar3;
      }
    }
    puVar2 = (undefined4 *)*puVar2;
  } while( true );
}

