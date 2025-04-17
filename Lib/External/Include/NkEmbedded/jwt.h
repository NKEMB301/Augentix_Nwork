#include <NkUtils/types.h>

#if !defined(NK_JWT_H_)
#define NK_JWT_H_
NK_CPP_EXTERN_BEGIN

//jwtHS512
int NK_JWT_Init();

/**
 * @brief jwt
 * @param jwt jwt
 * @param user 
 * @param len user
 * @return 0-1
 */
int NK_JWT_Verify(char *jwt, char *user, int len);

/**
 * @brief jwt
 * @param user 
 * @param jwt jwt
 * @param len jwt
 * @return 0-1
 */
int NK_JWT_Create(char *user, char *jwt, int len);

NK_CPP_EXTERN_END
#endif /* NK_JWT_H_ */
