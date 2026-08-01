/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_174e_030b at 174e:030b
 * Census entries: 0F5E:030B
 */


undefined2 __cdecl16far FUN_174e_030b(undefined4 param_1)

{
  int iVar1;
  int iVar2;
  char local_5c [90];
  
  local_5c[0] = '\0';
  iVar1 = FUN_2bbc_150a((int)param_1,param_1._2_2_,0x4fe3);
  iVar2 = DAT_6194_000c;
  if (DAT_6194_000c <= iVar1) {
    for (; 0 < iVar2; iVar2 = iVar2 + -1) {
      if (*(char *)((int)param_1 + iVar2) == ' ') {
        local_5c[0] = '\0';
        FUN_2bbc_1498(local_5c);
        *(undefined1 *)((int)param_1 + iVar2) = 0;
        break;
      }
    }
  }
  if (DAT_6194_0016 == 0) {
    if (DAT_5057_0139 == 5) goto LAB_174e_039b;
  }
  else if (DAT_5057_0139 == 4) {
LAB_174e_039b:
    FUN_174e_009e();
  }
  FUN_1000_11c6(DAT_6194_0993,
                (DAT_5057_000c + 1) * DAT_6194_09a3 + (DAT_6194_09a9 / 2 + 5) * DAT_5057_0139);
  FUN_4625_0d4c(DAT_6194_099d,(int)param_1,param_1._2_2_);
  DAT_5057_0139 = DAT_5057_0139 + 1;
  DAT_509f_0014 = FUN_2bbc_150a((int)param_1,param_1._2_2_);
  if (DAT_6194_000c <= DAT_509f_0014) {
    DAT_509f_0014 = DAT_6194_000c + -1;
  }
  if (local_5c[0] == '\0') {
    return 0;
  }
  if (DAT_6194_0016 == 0) {
    if (DAT_5057_0139 != 5) goto LAB_174e_0469;
  }
  else if (DAT_5057_0139 != 4) goto LAB_174e_0469;
  FUN_174e_009e();
LAB_174e_0469:
  FUN_1000_11c6(DAT_6194_0993,
                (DAT_5057_000c + 1) * DAT_6194_09a3 + (DAT_6194_09a9 / 2 + 5) * DAT_5057_0139);
  FUN_4625_0d4c(DAT_6194_099d,local_5c);
  DAT_5057_0139 = DAT_5057_0139 + 1;
  DAT_509f_0014 = FUN_2bbc_150a(local_5c);
  return 0;
}

