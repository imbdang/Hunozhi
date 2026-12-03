#ifndef __COPYRIGHT_VERIFICATION_H__
#define __COPYRIGHT_VERIFICATION_H__


#define MAX_ENCRYPTED_DATA_LEN      (2048)        //The maximum length of the encrypted ciphertext


/**
 * @brief Interface type of custom encryption algorithm
 * 
 */
typedef int (*ENCRYPT_CALLBACK)(char * in_buffer, int in_len, char *out_buffer, int out_len);



/**
 * @brief Verify whether the software has been copied through a custom encryption algorithm
 * 
 * @param ec_func Function pointer for passing in a custom encryption algorithm
 * @param out_len Used to specify the length of the encrypted ciphertext
 * @return int Returns whether the verification function is running normally, 0: it is not running normally or the verification fails, 1: the verification is passed.
 */
extern int copyright_verification1(ENCRYPT_CALLBACK ec_func, int out_len);


/**
 * @brief Verify whether the software has been copied through the default encryption algorithm and password
 * 
 * @param password Encrypted password
 * @param password_len Encryption password length
 * @return int Returns whether the verification function is running normally, 0: it is not running normally or the verification fails, 1: the verification is passed.
 */
extern int copyright_verification2(char * password, int password_len);



#endif //__COPYRIGHT_VERIFICATION_H__


