#pragma once
#include <algorithm>


template<typename T>
class SPSCQueue
{
public:

	SPSCQueue(int bufferSize = 300)
		: capacity_(bufferSize), writePos_(0), readPos_(0)
	{
		buffer_ = new T[capacity_];
	}

	~SPSCQueue()
	{
		delete[] buffer_;
	}

	SPSCQueue(const SPSCQueue&) = delete;
	SPSCQueue& operator=(const SPSCQueue&) = delete;

	void Clear()
	{
		writePos_ = 0;
		readPos_ = 0;
	}

	int UseSize() const
	{
		//return readPos_ <= writePos_
		//	? writePos_ - readPos_
		//	: writePos_ + capacity_ - readPos_;

		int r = readPos_;
		int w = writePos_;

		return r <= w ? w - r : w + capacity_ - r;
	}

	int FreeSize() const
	{
		return capacity_ - UseSize() - 1;
	}

	//bool IsFull() const
	//{
	//	return (writePos_ + 1) % capacity_ == readPos_;
	//}

	void Enqueue(T data)
	{
		if (FreeSize() < 1)
		{
			__debugbreak();
		}

		buffer_[writePos_] = data;

		writePos_ = (writePos_ + 1) % capacity_;
	}

	bool Dequeue(T& data)
	{
		if (UseSize() < 1)
			return false;

		data = buffer_[readPos_];

		readPos_ = (readPos_ + 1) % capacity_;

		return true;
	}

private:

	T* buffer_;

	int capacity_;
	int writePos_;
	int readPos_;
};
