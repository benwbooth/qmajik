/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_227b_489a at 227b:489a
 * Census entries: 1A8B:489A
 */


undefined2 __cdecl16far FUN_227b_489a(undefined4 param_1,uint param_2)

{
  undefined4 *puVar1;
  undefined4 uVar2;
  int iVar3;
  undefined4 *puVar4;
  undefined2 uVar5;
  int iVar6;
  undefined2 uVar7;
  undefined4 *local_12;
  undefined4 *local_e;
  int iStack_c;
  
  uVar7 = 0x4fe3;
  uVar5 = (undefined2)((ulong)param_1 >> 0x10);
  iVar3 = (int)param_1;
  if (*(int *)(iVar3 + 0x1c) != 0 || *(int *)(iVar3 + 0x1e) != 0) {
    local_12 = (undefined4 *)*(undefined4 *)(iVar3 + 0x1c);
    for (iVar3 = 0; iVar3 < 0x10; iVar3 = iVar3 + 1) {
      puVar1 = (undefined4 *)*local_12;
      iVar6 = (int)((ulong)puVar1 >> 0x10);
      puVar4 = (undefined4 *)puVar1;
      if (puVar4 != (undefined4 *)0x0 || iVar6 != 0) {
        uVar2 = *(undefined4 *)((uint)*(byte *)((int)puVar4 + 0x13) * 4 + 0x4187);
        uVar2 = *(undefined4 *)((int)uVar2 + (uint)*(byte *)((int)puVar4 + 0x12) * 0xb + 5);
        if (((param_2 != 0) &&
            ((*(uint *)((int)uVar2 + (uint)*(byte *)((int)puVar4 + 0xf) * 0x21 + 0x1d) & param_2) !=
             0)) || (param_2 == 0)) {
          FUN_227b_00cb(puVar4,iVar6,*(undefined2 *)(iVar3 * 4 + 0x72),
                        *(undefined2 *)(iVar3 * 4 + 0x74),uVar7);
        }
        if ((*(uint *)(puVar4 + 4) | 1) != 0) {
          puVar1 = (undefined4 *)*puVar1;
          while( true ) {
            local_e = (undefined4 *)puVar1;
            iStack_c = (int)((ulong)puVar1 >> 0x10);
            if (local_e == (undefined4 *)0x0 && iStack_c == 0) break;
            uVar2 = *(undefined4 *)((uint)*(byte *)((int)local_e + 0x13) * 4 + 0x4187);
            uVar2 = *(undefined4 *)((int)uVar2 + (uint)*(byte *)((int)local_e + 0x12) * 0xb + 5);
            if ((*(uint *)((int)uVar2 + (uint)*(byte *)((int)local_e + 0xf) * 0x21 + 0x1f) & 0x4000)
                != 0) {
              FUN_227b_00cb(local_e,iStack_c,0x1898,(char *)s_Opal_gem_50ae_4d61 + 3,uVar7);
            }
            puVar1 = (undefined4 *)*puVar1;
          }
        }
      }
      local_12 = (undefined4 *)CONCAT22(local_12._2_2_,(undefined4 *)local_12 + 1);
    }
  }
  return 0;
}

