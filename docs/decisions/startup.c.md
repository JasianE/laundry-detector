# Decision

Have one reset handler and a default handler that covers the rest of the interrupts -- for now.
Use this .c file as the collection where all the interrupts live or are defined and can then modify vector table definitions from in here

Vector table stuff is also defined in here because why not