#ifndef __DICHOTOMY_FIND_H__
#define __DICHOTOMY_FIND_H__



#ifdef __cplusplus
extern "C" {
#endif


//Callback function type for binary search
//pValue: pointer to the value to be found
//index: Specifies the index number of the item used for comparison
//CallbackPara: callback parameter, optional, used to pass parameters to the callback function, can be used to pass an array to the callback function
typedef int (*COMPARE_CALLBACK)(void *pValue, int index, void *CallbackPara);


//binary search
//pValue: pointer to the value to be found
//MinIndex: the lower limit of the search range
//MaxIndex: the upper limit of the search range
//CompareFunc: callback function used to compare the search value with the value of the specified index
//CallbackPara: callback parameter, optional, used to pass parameters to the callback function, can be used to pass an array to the callback function
//Return value: greater than or equal to 0, the returned index number is the found index number. If it is less than 0, the search failed and was not found.
int dichotomy_find(void *pValue, int MinIndex, int MaxIndex,COMPARE_CALLBACK CompareFunc,void *CallbackPara);



#ifdef __cplusplus
}
#endif

#endif

