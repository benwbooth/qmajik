/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_44f9_0039 at 44f9:0039
 * Census entries: 3D09:0039
 */


int __cdecl16far FUN_44f9_0039(undefined2 param_1,undefined2 param_2,undefined4 param_3,int param_4)

{
  undefined2 *puVar1;
  bool bVar2;
  undefined4 *puVar3;
  int iVar4;
  int in_DX;
  undefined4 uVar5;
  undefined4 local_6;
  
  FUN_4625_1249(4,0x4fe3);
  local_6 = (undefined4 *)*(undefined4 *)((int)param_3 + 0x14);
  while ((undefined4 *)local_6 != (undefined4 *)0x0 || local_6._2_2_ != 0) {
    puVar3 = (undefined4 *)FUN_141d_2648((undefined4 *)local_6,local_6._2_2_,0x408);
    uVar5 = CONCAT22(in_DX,param_4);
    local_6 = (undefined4 *)CONCAT22(in_DX,puVar3);
    if (puVar3 == (undefined4 *)0x0 && in_DX == 0) break;
    if (*(int *)((int)puVar3 + 10) != 0) {
      puVar1 = (undefined2 *)(*(int *)((int)puVar3 + 10) * 4 + 0x16d1);
      uVar5 = (*(code *)*puVar1)(0x141d,param_1,param_2,puVar3,in_DX,param_4);
    }
    iVar4 = (int)((ulong)uVar5 >> 0x10);
    param_4 = (int)uVar5;
    bVar2 = in_DX != 0;
    in_DX = iVar4;
    if (puVar3 != (undefined4 *)0x0 || bVar2) {
      local_6 = (undefined4 *)*local_6;
    }
  }
  iVar4 = FUN_174e_0573(2);
  return (3 - iVar4) + param_4;
}

