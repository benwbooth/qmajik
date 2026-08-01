/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_2de8_05d2 at 2de8:05d2
 * Census entries: 25F8:05D2
 */


bool __cdecl16far FUN_2de8_05d2(int param_1,int param_2,int param_3)

{
  int iVar1;
  int iVar2;
  int iVar3;
  
  iVar1 = FUN_2de8_0495(param_1,param_2,0x4fe3);
  iVar2 = FUN_2de8_0495(*(int *)(param_3 * 2 + 0x24) + param_1,
                        *(int *)(param_3 * 2 + 0x10) + param_2);
  iVar3 = FUN_2de8_0495(*(int *)(*(int *)(param_3 * 2 + 0x19cd) * 2 + 0x24) + param_1,
                        *(int *)(*(int *)(param_3 * 2 + 0x19cd) * 2 + 0x10) + param_2);
  return 1 < iVar1 + iVar2 + iVar3;
}

