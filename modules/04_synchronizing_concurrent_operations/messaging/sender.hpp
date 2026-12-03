#pragma once
#include "queue.hpp"
namespace messaging{
	class sender{
		queue* q;
		public:
		//constru.
		sender(): q(nullptr){}
		explicit sender(queue* q_):q(q_){}

		//template_fn:pushes the message in the queue
		template<typename Message>
		void send(const Message& msg){
			if(q){
				q->push(msg);
			}
		}
	};
}
