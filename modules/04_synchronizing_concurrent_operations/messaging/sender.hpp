#pragma once
#include "queue.hpp"
namespace messaging{
	class sender{
		queue* q;
		public:
		sender(): q(nullptr){}
		explicit sender(queue* q_):q(q_){}
		template<typename Message>
		void send(const Message& msg){
			if(q){
				q->push(msg);
			}
		}
	};
}
