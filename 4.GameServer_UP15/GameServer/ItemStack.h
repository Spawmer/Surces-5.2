// ItemStack.h: interface for the CItemStack class.
//
//////////////////////////////////////////////////////////////////////

#pragma once

struct ITEM_STACK_INFO
{
	int Index;
	int Level;
	int MaxStack;
	int CreateItemIndex;
};

class CItemStack
{
public:
	CItemStack();
	virtual ~CItemStack();
	void Load(char* path);
	int GetItemMaxStack(int index,int level=-1);
	int GetCreateItemIndex(int index,int level=-1);
private:
	std::map<std::pair<int,int>,ITEM_STACK_INFO> m_ItemStackInfo;
};

extern CItemStack gItemStack;
