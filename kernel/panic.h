#ifndef PANIC_H
#define PANIC_H

/* @pt Para tudo e diz por quê. O compilador troca __FILE__ e __LINE__ pelo */
/* @pt lugar onde PANIC foi escrito; numa função, seria sempre o mesmo lugar. */
/* @en Stops everything and says why. The compiler replaces __FILE__ and __LINE__ */
/* @en with the place where PANIC was written; in a function, it would never change. */
#define PANIC(reason) panic_at(reason, __FILE__, __LINE__)

_Noreturn void panic_at(const char *reason, const char *file, int line);

#endif
