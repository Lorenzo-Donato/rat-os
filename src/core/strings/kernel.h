#ifndef RATOS_STRINGS_KERNEL_H
#define RATOS_STRINGS_KERNEL_H

/* The strings of the RatKernel. Included by core/i18n.h only. */
#define RATOS_STRINGS_KERNEL(X) \
    X(S_HELP_KERNEL, "  kernel   monta o seu RatKernel para rodar no QEMU", \
                     "  kernel   puts your RatKernel together, for QEMU") \
    X(S_MI_NEED_FREESTANDING, "A saída está certa, mas o kernel não tem biblioteca. Tire printf, malloc, strlen e afins, ler() e os #include deles.", \
                              "The output is right, but the kernel has no library. Take out printf, malloc, strlen and the like, ler() and their #includes.") \
    X(S_KN_TITLE, "RATKERNEL: as peças vêm das missões do ato 11 da RatStudio.", \
                  "RATKERNEL: its parts come from the missions of act 11 of RatStudio.") \
    X(S_KN_READY, "  [ok] %s: %s", "  [ok] %s: %s") \
    X(S_KN_FAILS, "  [!!] %s: %s. A missão ainda não aceita este código.", \
                  "  [!!] %s: %s. The mission does not accept this code yet.") \
    X(S_KN_EMPTY, "  [  ] %s: %s. É a próxima.", "  [  ] %s: %s. This one is next.") \
    X(S_KN_OPEN, "O kernel liga com celula e escreve. Termine as duas em estudio (F6 mostra a trilha) e digite kernel de novo.", \
                 "The kernel starts with celula and escreve. Finish both in studio (F6 shows the trail) and type kernel again.") \
    X(S_KN_NO_SAVE, "Sem um jogo salvo não há pasta onde montar o kernel.", \
                    "Without a saved game there is no folder to put the kernel in.") \
    X(S_KN_CLASH, "As peças não ligam juntas: %s. Se é uma função auxiliar, ponha static nela.", \
                  "The parts do not link together: %s. If it is a helper function, make it static.") \
    X(S_KN_DISK, "Não consegui gravar em %s. Falta espaço ou permissão?", \
                 "Could not write to %s. Is there room, and permission?") \
    X(S_KN_WRITTEN, "Kernel montado em:", "Kernel put together in:") \
    X(S_KN_MISSING, "Peças que faltam: %d. Ele liga assim mesmo, e cada uma acrescenta algo: repita kernel depois da missão.", \
                    "Parts missing: %d. It starts anyway, and each one adds something: repeat kernel after the mission.") \
    X(S_KN_KEPT, "Mantive o que você mudou lá (%s, arquivos: %d).", "Kept what you changed there (%s, files: %d).") \
    X(S_KN_HOW, "Agora ele sai do jogo. No terminal do seu computador, com clang, lld e QEMU instalados:", \
                "Now it leaves the game. In your computer's terminal, with clang, lld and QEMU installed:") \
    X(S_KN_COPIED, "O comando já está na área de transferência. Como instalar: %s, nessa pasta.", \
                   "The command is on the clipboard. How to install: %s, in that folder.") \
    X(S_KN_NEXT, "Fim da trilha. Com as peças do ato 11 prontas, digite kernel na mesa e monte o seu RatKernel.", \
                 "End of the trail. With the parts of act 11 ready, type kernel at the desk and build your RatKernel.")

#endif
