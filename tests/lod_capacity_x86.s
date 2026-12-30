.text
.globl reset_bank,trim,set_limits,set_pool,set_reserve,insert,lookup,rank,swap_bank,consume
reset_bank:
 mov 4(%esp),%eax
 mov $0x4f2a40,%edx
 jmp *%edx
trim:
 mov 4(%esp),%eax
 mov $0x4f3180,%edx
 jmp *%edx
set_limits:
 mov 4(%esp),%ecx
 mov 8(%esp),%eax
 mov $0x4f32c0,%edx
 jmp *%edx
set_pool:
 mov 4(%esp),%eax
 mov $0x5424d0,%edx
 jmp *%edx
set_reserve:
 mov 4(%esp),%eax
 mov $0x542500,%edx
 jmp *%edx
insert:
 mov 4(%esp),%eax
 mov 8(%esp),%ecx
 push 20(%esp)
 push 20(%esp)
 push 20(%esp)
 mov $0x4f3030,%edx
 call *%edx
 movzbl %al,%eax
 ret
lookup:
 push %esi
 mov 8(%esp),%eax
 mov 12(%esp),%esi
 mov $0x4f2eb0,%edx
 call *%edx
 pop %esi
 ret
rank:
 push %esi
 mov 8(%esp),%esi
 mov $0x4f3250,%edx
 call *%edx
 pop %esi
 ret
swap_bank:
 push %ebp
 mov 8(%esp),%ebp
 mov $0x4f2e6d,%eax
 call *%eax
 mov %ecx,%eax
 pop %ebp
 ret
consume:
 push 4(%esp)
 mov $0x541e00,%eax
 call *%eax
 add $4,%esp
 ret
.section .note.GNU-stack,"",@progbits
