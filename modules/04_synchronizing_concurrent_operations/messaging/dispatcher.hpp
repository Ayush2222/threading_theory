#pragma once
#include "queue.hpp"
#include "template_dispatcher.hpp"
#include <memory>
#include <utility>
namespace messaging{
	class close_queue{};

	class dispatcher{
		//data_members: pointer_to_q and chained
		queue* q;
		bool chained;
		//deleted copy semantics
		dispatcher(const dispatcher&)=delete;
		dispatcher& operator=(const dispatcher&)=delete;
		//for every specialization to access this class's private members
		template<typename Dispatcher, typename Msg, typename Func>
		friend class TemplateDispatcher;
		//waits for a msg if queue empty and calls dispatch on the msg
		void wait_and_dispatch(){
			for(;;){
				auto msg = q->wait_and_pop();
				dispatch(msg);
			}
		}
		//gets the message and checks if the message is of type=close_queue
		//-true -> throws which is received by destructor
		//-false -> returns false
		bool dispatch(const std::shared_ptr<message_base>& msg){
			if(dynamic_cast<wrapped_message<close_queue>*>(msg.get())){
				throw close_queue();
			}
			return false;
		}

		public:
		//constructs a dispatcher by moving other dispatcher and this get chained behind the other so other.chained=true;
		dispatcher(dispatcher&& other):q(other.q), chained(other.chained){
			other.chained=true;
		}
		//creates a dispatcher and chained = false as not yet moved to other dispatcher
		explicit dispatcher(queue* q_): q(q_), chained(false){}
		
		//the usual call to handle function:
		//reciver.wait() -> dispatcher
		//.handle<message>(lambda)
		//message=struct_name = typename and lambda is used as the third parameter after resolution of Func from the input
		//dispatcher is found out from the caller i.e. receiver.wait()
		//returns a template dispatcher with the same message and func as given and dispatcher itself***
		template<typename Message, typename Func>
		TemplateDispatcher<dispatcher, Message, Func> handle(Func&& f){
			return TemplateDispatcher<dispatcher, Message, Func>(q,this,std::forward<Func>(f));
		}
		
		//destructor checks if not chained then calls wait_and_dispatch
		//else returns
		//wait_and_dispatch may throw thus noexcept(false) is used
		//by default it is noexcept(true)
		~dispatcher() noexcept(false){
			if(!chained){
				wait_and_dispatch();
			}
		}
	};
}
