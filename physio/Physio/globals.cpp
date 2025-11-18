#include "globals.h"
#include "MemoryManager.h"
#include <stdexcept>
#include <iostream>

//void* operator new(size_t size)
//{
//    MemoryManager& manager = MemoryManager::Get();
//
//    std::cout << "Allocating memory of size: " << size << "\n";
//
//    return manager.Allocate(size);
//}
//
//void operator delete(void* pMem)
//{
//    MemoryManager& manager = MemoryManager::Get();
//
//    std::cout << "De-allocating memory\n";
//
//    manager.Deallocate(pMem);
//}
