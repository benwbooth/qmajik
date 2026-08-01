/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_141d_1816 at 141d:1816
 * Census entries: 0C2D:1816
 */


undefined2 __cdecl16far FUN_141d_1816(int param_1,int param_2,int param_3)

{
  char cVar1;
  int iVar2;
  int iVar3;
  int iVar4;
  int iVar5;
  int iVar6;
  undefined2 uVar7;
  undefined2 uVar8;
  int local_8;
  int local_6;
  
  uVar8 = 0x4fe3;
  iVar2 = param_2 + DAT_5057_000c;
  if (0x31 < iVar2) {
    iVar2 = 0x31;
  }
  iVar3 = param_1 + DAT_5057_000e;
  if (99 < iVar3) {
    iVar3 = 99;
  }
  local_6 = param_1;
  iVar5 = 0;
  do {
    local_8 = param_2;
    if (DAT_5057_000e <= iVar5) {
      DAT_5057_0129 = DAT_5057_0114;
      DAT_5057_012b = DAT_5057_0116;
      if (param_3 != 0) {
        FUN_4625_0f4d(uVar8);
      }
      return 0;
    }
    for (iVar6 = 0; iVar6 < DAT_5057_000c; iVar6 = iVar6 + 1) {
      if ((iVar3 < local_6) || (iVar2 < local_8)) {
LAB_141d_1972:
        FUN_1000_16bc((iVar5 + 1) * DAT_6194_098b,(iVar6 + 1) * DAT_6194_09a3,DAT_5057_0110,
                      DAT_5057_0112,0);
      }
      else {
        uVar7 = (undefined2)((ulong)DAT_5057_013b >> 0x10);
        iVar4 = (int)DAT_5057_013b;
        cVar1 = *(char *)(iVar4 + local_6 * 100 + local_8 * 2);
        if (cVar1 == ' ') {
          if (*(char *)(iVar4 + (DAT_5057_0129 + iVar5) * 100 + (DAT_5057_012b + iVar6) * 2) != ' ')
          goto LAB_141d_1972;
        }
        else if ((((99 < DAT_5057_0129 + iVar5) || (0x31 < DAT_5057_012b + iVar6)) ||
                 (*(char *)(iVar4 + (DAT_5057_0129 + iVar5) * 100 + (DAT_5057_012b + iVar6) * 2) !=
                  cVar1)) || (param_3 != 0)) {
          FUN_1000_16bc((iVar5 + 1) * DAT_6194_098b,(iVar6 + 1) * DAT_6194_09a3,DAT_5057_0110,
                        DAT_5057_0112,0);
          FUN_1000_11c6((iVar5 + 1) * DAT_6194_098b,(iVar6 + 1) * DAT_6194_09a3);
          DAT_5057_0060 = cVar1;
          FUN_4625_0d4c(0,0x60,(char *)s_broad_sword_50ae_43a2 + 5);
        }
      }
      local_8 = local_8 + 1;
    }
    local_6 = local_6 + 1;
    iVar5 = iVar5 + 1;
  } while( true );
}

