#pragma once
#define minX -10.0f
#define maxX 30.0f
#define minZ -30.0f
#define maxZ 30.0f

// gravity - change it and see what happens (usually negative!)
const float gravity = -19.81f;

void* operator new (size_t size);
void operator delete (void* pMem);