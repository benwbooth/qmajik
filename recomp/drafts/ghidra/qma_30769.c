/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3f51_1259 at 3f51:1259
 * Census entries: 3761:1259
 */


undefined2 __cdecl16far FUN_3f51_1259(undefined2 param_1,undefined2 param_2,int param_3,int param_4)

{
  byte *pbVar1;
  undefined4 *puVar2;
  undefined4 uVar3;
  undefined1 uVar4;
  uint uVar5;
  int iVar6;
  uint uVar7;
  uint uVar8;
  undefined2 uVar9;
  undefined4 *local_a;
  int iStack_8;
  
  uVar9 = 0x4fe3;
  puVar2 = (undefined4 *)
           *(undefined4 *)
            ((int)DAT_50ac_000a + *(int *)((int)DAT_5057_0108 + param_3 * 400 + param_4 * 8) * 4);
  while( true ) {
    local_a = (undefined4 *)puVar2;
    iStack_8 = (int)((ulong)puVar2 >> 0x10);
    if (local_a == (undefined4 *)0x0 && iStack_8 == 0) {
      return 1;
    }
    uVar3 = *(undefined4 *)((uint)*(byte *)((int)local_a + 0x13) * 4 + 0x4187);
    uVar7 = 0;
    if (*(char *)((int)uVar3 + (uint)*(byte *)((int)local_a + 0x12) * 0xb) == '^') break;
    uVar5 = FUN_141d_2648(*(undefined2 *)(local_a + 5),*(undefined2 *)((int)local_a + 0x16),0x56,
                          uVar9);
    uVar7 = uVar7 | uVar5;
    if (uVar7 != 0) break;
    puVar2 = (undefined4 *)*puVar2;
  }
  uVar5 = FUN_141d_2648(*(undefined2 *)(local_a + 5),*(undefined2 *)((int)local_a + 0x16),0x42,uVar9
                       );
  uVar8 = uVar7 | uVar5;
  if (uVar8 != 0) {
    *(undefined2 *)(uVar5 + 10) = 0x79;
  }
  iVar6 = FUN_141d_2648(*(undefined2 *)(local_a + 5),*(undefined2 *)((int)local_a + 0x16),0x55,uVar9
                       );
  if (iVar6 != 0 || uVar8 != 0) {
    *(undefined2 *)(iVar6 + 8) = 0;
    *(undefined2 *)(iVar6 + 0xe) = 0;
  }
  uVar4 = FUN_1d01_0eef(param_3,param_4);
  *(undefined1 *)((int)DAT_5057_013b + param_3 * 100 + param_4 * 2) = uVar4;
  iVar6 = FUN_141d_1a33(param_3,param_4);
  if (iVar6 != 0) {
    FUN_1000_11c6(((param_3 - DAT_5057_0114) + 1) * DAT_6194_098b,
                  ((param_4 - DAT_5057_0116) + 1) * DAT_6194_09a3);
    DAT_5057_0060 = *(undefined1 *)((int)DAT_5057_013b + param_3 * 100 + param_4 * 2);
    FUN_4625_0d4c(0,0x60,(char *)s_broad_sword_50ae_43a2 + 5);
  }
  pbVar1 = (byte *)((int)DAT_5057_013b + param_3 * 100 + param_4 * 2 + 1);
  *pbVar1 = *pbVar1 | 1;
  return 0;
}

