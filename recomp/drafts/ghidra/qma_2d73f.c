/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3bd6_19df at 3bd6:19df
 * Census entries: 33E6:19DF
 */


/* WARNING: Removing unreachable block (ram,0x0003d77b) */

undefined2 __cdecl16far FUN_3bd6_19df(undefined4 param_1,undefined4 param_2)

{
  int iVar1;
  int iVar2;
  int iVar3;
  int iVar4;
  uint uVar5;
  undefined2 uVar6;
  undefined2 uVar7;
  undefined2 unaff_SS;
  uint local_12;
  uint local_10;
  int local_e;
  int iStack_c;
  undefined2 local_a;
  int local_8;
  undefined2 local_6;
  undefined2 local_4;
  
  uVar6 = (undefined2)((ulong)param_1 >> 0x10);
  iVar3 = (int)param_1;
  if (*(int *)(iVar3 + 0x10) != 0x80) {
    uVar7 = (undefined2)((ulong)param_2 >> 0x10);
    iVar4 = (int)param_2;
    if (*(int *)(iVar4 + 0xc) != 0x80) {
      local_6 = *(undefined2 *)(iVar4 + 0x12);
      *(char *)(iVar3 + 10) = *(char *)(iVar3 + 10) - (char)local_6;
      uVar5 = (uint)*(byte *)(iVar3 + 0xc);
      if (uVar5 == 0) {
        uVar5 = 10;
      }
      iVar4 = *(int *)(iVar4 + 0x12) * 10;
      iVar1 = iVar4 / (int)uVar5;
      iVar4 = iVar4 % (int)uVar5;
      iVar2 = iVar1;
      if (iVar1 < 1) {
        iVar2 = 1;
      }
      local_e = FUN_1d01_117a(iVar3,uVar6,0xb,0,iVar2,0,0,0x4fe3);
      *(uint *)(local_e + 0xc) = *(uint *)(local_e + 0xc) | 1;
      iStack_c = iVar4;
      local_4 = FUN_141d_097d((uint)*(byte *)(iVar3 + 0xd) - DAT_5ca5_19e1,
                              (uint)*(byte *)(iVar3 + 0xe) - DAT_5ca5_19e3);
      iVar4 = iVar1 % 10;
      FUN_3bd6_1b84(*(undefined1 *)(iVar3 + 0xd),*(undefined1 *)(iVar3 + 0xe),&local_12,unaff_SS,
                    &local_10,unaff_SS,iVar1 / 10,local_4);
      local_a = FUN_31b3_00f9(0x3f,0,local_12 << 8 | local_10,0,0);
      local_8 = iVar4;
      FUN_31b3_01cb(local_e,iStack_c,local_a,iVar4);
      local_12 = (uint)*(byte *)(iVar3 + 0xd);
      local_10 = (uint)*(byte *)(iVar3 + 0xe);
      FUN_1af5_0cd1(iVar3,uVar6);
      *(undefined1 *)(iVar3 + 0xd) = (undefined1)local_12;
      *(undefined1 *)(iVar3 + 0xe) = (undefined1)local_10;
      FUN_3f51_2f37(iVar3,uVar6,local_e,iStack_c);
      return 0;
    }
  }
  return 1;
}

