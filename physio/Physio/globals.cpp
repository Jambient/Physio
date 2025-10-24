#include "globals.h"
#include "MemoryManager.h"
#include <stdexcept>
#include <iostream>

//void* operator new(size_t size)
//{
//    MemoryManager* manager = MemoryManager::Get();
//    if (!manager->HasInit())
//    {
//        throw std::runtime_error("Memory Manager must be initialized before attempting to allocate memory");
//    }
//
//    //std::cout << "Allocating memory of size: " << size << "\n";
//
//    return manager->Allocate(size);
//}
//
//void operator delete(void* pMem)
//{
//    MemoryManager* manager = MemoryManager::Get();
//    if (!manager->HasInit())
//    {
//        throw std::runtime_error("Memory Manager must be initialized before attempting to de-allocate memory");
//    }
//
//    //std::cout << "De-allocating memory\n";
//
//    manager->Deallocate(pMem);
//}
