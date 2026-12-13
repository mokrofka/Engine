#ifndef NO_IMPORT_LIB
import com;
#endif

#define unit_local_var static
#define CONST static const

#define KB (1 << 10)
#define MB (1 << 20)

#define Loop(it, c) for(i32 it = 0; it < c; ++it)

#define VS_Entry [shader("vertex")]
#define FS_Entry [shader("fragment")]
#define CS_Entry [shader("compute")]

#define st state[0]
