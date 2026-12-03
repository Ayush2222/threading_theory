#pragma once
#include "queue.hpp"
#include <memory>
#include <utility>
namespace messaging{
	template<typename PreviousDispatcher, typename Msg, typename Func>
	class TemplateDispatcher{
		//data:
		queue* q;
		PreviousDispatcher* prev;
		Func f;
		bool chained;
		//deleted_copy_semantics
		TemplateDispatcher(const TemplateDispatcher&) = delete;
		TemplateDispatcher& operator=(const TemplateDispatcher&) = delete;
		//friended_the_same_class_with all parameters indep of this class parameters
		template<typename Dispatcher, typename OtherMsg, typename OtherFunc>
		friend class TemplateDispatcher;
		//waits_for_message_and_then_dispatches
		void wait_and_dispatch(){
			for(;;){
				auto msg=q->wait_and_pop();
				if(dispatch(msg))
					break;
			}
		}
		//if the msg is of type Msg then run f(Msg) else send this to the previous dispatcher. Msg is a struct and msg will be a object of that type
		bool dispatch(const std::shared_ptr<message_base>& msg){
			if(wrapped_message<Msg>* wrapper = dynamic_cast<wrapped_message<Msg>*>(msg.get())){
				f(wrapper->contents);
				return true;
			}else{
				return prev->dispatch(msg);
			}
		}
		public:
		//move_constructor
		TemplateDispatcher(TemplateDispatcher&& other):q(other.q), prev(other.prev), f(std::move(other.f)), chained(other.chained){
			other.chained = true;
		}
		//constructor using a previousDispatcher which is a normal dispatcher(i think)
		TemplateDispatcher(queue* q_, PreviousDispatcher* prev_, Func&& f_):q(q_), prev(prev_), f(std::forward<Func>(f_)), chained(false){
			prev_->chained=true;
		}
		//invoked when we call handle on a template dispatcher with some othermsg template parameter and other func deduced parameter and the first parameter is a TemplateDispatcher<PreviousDispather, Msg, Func>
		//so the chained handles are essentially
		//using D0 = dispatcher         // D0 <=> reciver.wait();
		//using D1 = TemplateDispatcher<dispatcher, Msg1, Func1> // D1 <=> D0.handle<Msg1>(Func1);
		//using D2 = TemplateDispatcher<D1, Msg2, Func2> // D2 <=> D1.handle<Msg2>(Func2);
		//...
		template<typename OtherMsg, typename OtherFunc>
		TemplateDispatcher<TemplateDispatcher, OtherMsg, OtherFunc> handle(OtherFunc&& of){
			return TemplateDispatcher<TemplateDispatcher, OtherMsg, OtherFunc>(q, this, std::forward<OtherFunc>(of));
		}
		~TemplateDispatcher() noexcept(false){
			if(!chained){
				wait_and_dispatch();
			}
		}
	};
}
