#include <stdio.h>
#include <unistd.h>
#include <sys/syscall.h>
#include <linux/keyctl.h>
int main(){
  long id=syscall(SYS_keyctl,KEYCTL_GET_KEYRING_ID,KEY_SPEC_SESSION_KEYRING,1);
  long k=syscall(SYS_add_key,"keyring","fscrypt",NULL,0,KEY_SPEC_SESSION_KEYRING);
  printf("session=%ld fscrypt_keyring=%ld\n",id,k); return k<0;}
