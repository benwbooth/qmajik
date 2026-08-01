/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_31b3_2e29 at 31b3:2e29
 * Census entries: 29C3:2E29 2311:9A01
 */


bool __cdecl16far FUN_31b3_2e29(undefined4 param_1,undefined4 param_2)

{
  int iVar1;
  int iVar2;
  undefined2 uVar3;
  int iVar4;
  uint uVar5;
  undefined2 uVar6;
  undefined2 uVar7;
  bool bVar8;
  
  uVar6 = (undefined2)((ulong)param_2 >> 0x10);
  uVar5 = *(uint *)((int)param_2 + 8) & 0x7fff;
  iVar2 = (int)((ulong)uVar5 * 0x21 >> 0x10);
  uVar7 = (undefined2)((ulong)param_1 >> 0x10);
  iVar4 = (int)param_1;
  iVar1 = FUN_141d_2648(*(undefined2 *)(iVar4 + 0x14),*(undefined2 *)(iVar4 + 0x16),
                        *(undefined2 *)((int)((ulong)uVar5 * 0x21) + 0x15),0x4fe3);
  bVar8 = iVar2 == 0 && iVar1 == 0;
  if (bVar8) {
    uVar3 = (undefined2)((ulong)uVar5 * 0x21 >> 0x10);
    iVar1 = FUN_1d01_117a(iVar4,uVar7,*(undefined2 *)((int)((ulong)uVar5 * 0x21) + 0x15),0,
                          *(undefined2 *)((int)param_2 + 0x12),*(undefined2 *)(uVar5 * 0x21 + 0x17),
                          *(undefined2 *)(uVar5 * 0x21 + 0x11));
    *(undefined2 *)(iVar1 + 0xc) = 1;
    uVar6 = uVar3;
    uVar7 = FUN_31b3_00f9(0x1c,0,1,uVar5,0);
    FUN_31b3_01cb(iVar1,uVar3,uVar7,uVar6);
  }
  return bVar8;
}

