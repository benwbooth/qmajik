/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_2721_000d at 2721:000d
 * Census entries: 1F31:000D
 */


undefined4 * __cdecl16far FUN_2721_000d(undefined4 param_1)

{
  undefined4 *puVar1;
  undefined4 uVar2;
  undefined4 *puVar3;
  int iVar4;
  undefined2 uVar5;
  undefined2 uVar6;
  undefined4 local_a;
  undefined4 *local_6;
  
  uVar6 = 0x4fe3;
  puVar1 = (undefined4 *)*(undefined4 *)((int)param_1 + 0x18);
  local_6 = (undefined4 *)0x0;
  while (local_a._0_2_ = (undefined4 *)puVar1, puVar3 = (undefined4 *)local_a,
        local_a._2_2_ = (int)((ulong)puVar1 >> 0x10),
        (undefined4 *)local_a != (undefined4 *)0x0 || local_a._2_2_ != 0) {
    uVar2 = *(undefined4 *)((uint)*(byte *)((int)(undefined4 *)local_a + 0x13) * 4 + 0x4187);
    uVar5 = (undefined2)((ulong)uVar2 >> 0x10);
    iVar4 = (int)uVar2 + (uint)*(byte *)((int)(undefined4 *)local_a + 0x12) * 0xb;
    if ((((char *)*(int *)(iVar4 + 7) == (char *)s_long_knife_50ae_43f6 + 8) &&
        (*(int *)(iVar4 + 5) == 0x2890)) && (*(char *)((int)(undefined4 *)local_a + 0xf) == '\0')) {
      FUN_227b_00cb((undefined4 *)local_a,local_a._2_2_,0,0,uVar6);
      local_6 = (undefined4 *)local_a;
      local_a = puVar1;
      while ((puVar1 = local_a, (undefined4 *)local_a != (undefined4 *)0x0 || local_a._2_2_ != 0 &&
             ((*(uint *)((undefined4 *)local_a + 4) & 1) != 0))) {
        local_a = (undefined4 *)*local_a;
      }
    }
    local_a = puVar1;
    puVar1 = (undefined4 *)*local_a;
  }
  return local_6;
}

