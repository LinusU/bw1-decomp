#ifndef BW1_DECOMP_SLL_INCLUDED_H
#define BW1_DECOMP_SLL_INCLUDED_H

#include <stddef.h> /* For NULL */

template <class T> struct SLLNode
{
	SLLNode<T>* Next;
	SLLNode<T>* Prev;
	T*          Data;

	// BW1W120 inlined BW1M119 010e83e0
	SLLNode(T* data) : Next(NULL), Prev(NULL), Data(data) {}
};

template <class T, bool (*Order)(T*, T*)> class SLL
{
public:
	SLLNode<T>*   First;
	SLLNode<T>*   Last;
	SLLNode<T>*   Current;
	unsigned long Size;

	// BW1W120 inlined BW1M119 0130e380
	SLL()
	{
		First = Last = Current = NULL;
		Size = 0;
	}

	// BW1W120 inlined BW1M119 01002150
	T* GetFirst() { return First != NULL ? First->Data : NULL; }
	// BW1W120 inlined BW1M119 0104e650
	T* GetLast() { return Last != NULL ? Last->Data : NULL; }
	// BW1W120 inlined BW1M119 0104e6c0
	unsigned long GetSize() { return Size; }
	// BW1W120 inlined BW1M119 010eab30
	bool IsThisInList(T* data) const
	{
		for (SLLNode<T>* node = First; node != NULL; node = node->Next)
		{
			if (node->Data == data)
			{
				return true;
			}
		}
		return false;
	}
	// Inserts before the first element for which Order holds, or at the end when none does.
	// BW1W120 inlined BW1M119 010ea9b0
	void Add(T* data)
	{
		SLLNode<T>* node = new SLLNode<T>(data);
		if (Size == 0)
		{
			First = node;
			Last = node;
			Current = node;
		}
		else
		{
			bool inserted = false;
			for (SLLNode<T>* next = First; next != NULL && !inserted; next = next->Next)
			{
				if (Order(next->Data, data))
				{
					node->Prev = next->Prev;
					node->Next = next;
					if (First == next)
					{
						First = node;
					}
					else
					{
						next->Prev->Next = node;
					}
					next->Prev = node;
					Current = node;
					inserted = true;
				}
			}
			if (!inserted)
			{
				Last->Next = node;
				node->Prev = Last;
				Last = node;
				Current = node;
			}
		}
		Size++;
	}
	// BW1W120 inlined BW1M119 inlined
	T* GetCurrent() { return Current != NULL ? Current->Data : NULL; }
	// BW1W120 inlined BW1M119 0101fef0
	void MoveForward()
	{
		if (Current != NULL)
		{
			Current = Current->Next;
		}
	}
};

#endif /* BW1_DECOMP_SLL_INCLUDED_H */
