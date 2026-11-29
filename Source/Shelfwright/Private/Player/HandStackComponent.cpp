#include "Player/HandStackComponent.h"

#include "Books/Book.h"

bool UHandStackComponent::Push(ABook* Book)
{
	if (!::IsValid(Book) || Stack.Num() >= Capacity)
	{
		return false;
	}
	Book->SetBookState(EBookState::Held);
	Stack.Add(Book);
	OnStackChanged.Broadcast();
	return true;
}

ABook* UHandStackComponent::Pop()
{
	if (Stack.IsEmpty())
	{
		return nullptr;
	}
	ABook* Book = Stack.Pop().Get();
	OnStackChanged.Broadcast();
	return Book;
}

ABook* UHandStackComponent::Top() const
{
	return Stack.IsEmpty() ? nullptr : Stack.Last().Get();
}

void UHandStackComponent::RotateStack()
{
	if (Stack.Num() < 2)
	{
		return;
	}
	TObjectPtr<ABook> TopBook = Stack.Pop();
	Stack.Insert(TopBook, 0);
	OnStackChanged.Broadcast();
}
