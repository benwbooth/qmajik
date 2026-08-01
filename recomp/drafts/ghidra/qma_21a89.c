/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_2de8_3c09 at 2de8:3c09
 * Census entries: 25F8:3C09
 */


undefined2 __cdecl16far FUN_2de8_3c09(undefined4 param_1,undefined4 *param_2)

{
  byte bVar1;
  byte bVar2;
  int iVar3;
  int iVar4;
  int iVar5;
  undefined2 uVar6;
  
  uVar6 = 0x4fe3;
  iVar5 = (int)((ulong)param_1 >> 0x10);
  iVar4 = (int)param_1;
  bVar1 = *(byte *)(iVar4 + 0x2b);
  bVar2 = *(byte *)(iVar4 + 0x2c);
  DAT_5ca5_19e1 = (uint)bVar1;
  DAT_5ca5_19e3 = (uint)bVar2;
  for (; (undefined4 *)param_2 != (undefined4 *)0x0 || param_2._2_2_ != 0;
      param_2 = (undefined4 *)*param_2) {
    FUN_2de8_2e6e((undefined4 *)param_2,param_2._2_2_,
                  *(int *)((int)(undefined4 *)param_2 + 0x12) /
                  (int)(uint)*(byte *)((*(uint *)((undefined4 *)param_2 + 2) & 0x7fff) * 0x21 + 3),
                  (uint)bVar1,(uint)bVar2,uVar6);
    if ((*(uint *)((undefined4 *)param_2 + 3) & 2) == 0) break;
  }
  if ((DAT_5057_0145 != iVar5) || (DAT_5057_0143 != iVar4)) {
    iVar3 = FUN_3bd6_2237(iVar4,iVar5);
    *(int *)(iVar4 + 0x24) = *(int *)(iVar4 + 0x24) + iVar3;
  }
  return 1;
}

