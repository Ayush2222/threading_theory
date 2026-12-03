#pragma once
#include "queue.hpp"
#include "sender.hpp"
#include "dispatcher.hpp"
namespace messaging{
	class receiver{
		queue q;
		public:
		//usage: implicit conversion
		operator sender(){
			return sender(&q);
		}
		//releases a dispactcher
		dispatcher wait(){
			return dispatcher(&q);
		}
	};
}
