// c++98 port of `_1`, operator expressions and bind from Boost.Lambda
// linq uses them to emulate C# lambdas
// -
// https://github.com/boostorg/lambda/blob/a14036e312ffadfd65cb333b15602d2b3ab45ff3/include/boost/lambda/core.hpp#L67
// -
// https://github.com/boostorg/lambda/blob/a14036e312ffadfd65cb333b15602d2b3ab45ff3/include/boost/lambda/detail/operators.hpp
// -
// https://github.com/boostorg/lambda/blob/a14036e312ffadfd65cb333b15602d2b3ab45ff3/include/boost/lambda/detail/bind_functions.hpp

#pragma once

namespace pppp { namespace utils {
    namespace internal {
        template <typename A, typename B>
        struct ArithmeticResult;

        template <typename T>
        struct ArithmeticResult<T, T> {
            typedef T type;
        };

        template <typename T>
        struct Constant {
            T value;

            template <typename A>
            struct Result {
                typedef T type;
            };

            template <typename A>
            T operator()(const A&) const {
                return value;
            }
        };

        struct Argument {
            template <typename A>
            struct Result {
                typedef A type;
            };

            template <typename A>
            const A& operator()(const A& a) const {
                return a;
            }
        };

        struct MinusAction {
            template <typename X, typename Y>
            struct Result {
                typedef typename ArithmeticResult<X, Y>::type type;
            };

            template <typename X, typename Y>
            static typename Result<X, Y>::type apply(const X& x, const Y& y) {
                return x - y;
            }
        };

        struct DivideAction {
            template <typename X, typename Y>
            struct Result {
                typedef typename ArithmeticResult<X, Y>::type type;
            };

            template <typename X, typename Y>
            static typename Result<X, Y>::type apply(const X& x, const Y& y) {
                return x / y;
            }
        };

        struct LessAction {
            template <typename X, typename Y>
            struct Result {
                typedef bool type;
            };

            template <typename X, typename Y>
            static bool apply(const X& x, const Y& y) {
                return x < y;
            }
        };

        struct GreaterAction {
            template <typename X, typename Y>
            struct Result {
                typedef bool type;
            };

            template <typename X, typename Y>
            static bool apply(const X& x, const Y& y) {
                return x > y;
            }
        };

        struct EqualAction {
            template <typename X, typename Y>
            struct Result {
                typedef bool type;
            };

            template <typename X, typename Y>
            static bool apply(const X& x, const Y& y) {
                return x == y;
            }
        };

        struct AndAction {};

        struct OrAction {};

        template <typename L, typename R, typename Action>
        struct Binary {
            L l;
            R r;

            template <typename A>
            struct Result {
                typedef typename Action::template Result<typename L::template Result<A>::type,
                                                         typename R::template Result<A>::type>::type type;
            };

            template <typename A>
            typename Result<A>::type operator()(const A& a) const {
                return Action::apply(l(a), r(a));
            }
        };

        template <typename L, typename R>
        struct Binary<L, R, AndAction> {
            L l;
            R r;

            template <typename A>
            struct Result {
                typedef bool type;
            };

            template <typename A>
            bool operator()(const A& a) const {
                return l(a) && r(a);
            }
        };

        template <typename L, typename R>
        struct Binary<L, R, OrAction> {
            L l;
            R r;

            template <typename A>
            struct Result {
                typedef bool type;
            };

            template <typename A>
            bool operator()(const A& a) const {
                return l(a) || r(a);
            }
        };

        template <typename F>
        struct Not {
            F f;

            template <typename A>
            struct Result {
                typedef bool type;
            };

            template <typename A>
            bool operator()(const A& a) const {
                return !f(a);
            }
        };

        template <typename R, typename P1, typename E1>
        struct Call1 {
            R (*f)(P1);
            E1 e1;

            template <typename A>
            struct Result {
                typedef R type;
            };

            template <typename A>
            R operator()(const A& a) const {
                return f(e1(a));
            }
        };

        template <typename R, typename P1, typename P2, typename E1, typename E2>
        struct Call2 {
            R (*f)(P1, P2);
            E1 e1;
            E2 e2;

            template <typename A>
            struct Result {
                typedef R type;
            };

            template <typename A>
            R operator()(const A& a) const {
                return f(e1(a), e2(a));
            }
        };

        template <typename R, typename P1, typename P2, typename P3, typename P4, typename E1, typename E2,
                  typename E3, typename E4>
        struct Call4 {
            R (*f)(P1, P2, P3, P4);
            E1 e1;
            E2 e2;
            E3 e3;
            E4 e4;

            template <typename A>
            struct Result {
                typedef R type;
            };

            template <typename A>
            R operator()(const A& a) const {
                return f(e1(a), e2(a), e3(a), e4(a));
            }
        };

        template <typename R, typename C>
        struct CallMember0 {
            R (C::*f)();
            C* object;

            template <typename A>
            struct Result {
                typedef R type;
            };

            template <typename A>
            R operator()(const A&) const {
                return (object->*f)();
            }
        };

        template <typename M, typename C, typename E>
        struct Member {
            M C::* m;
            E e;

            template <typename A>
            struct Result {
                typedef M type;
            };

            template <typename A>
            M operator()(const A& a) const {
                return get(e(a));
            }

            M get(const C& object) const { return object.*m; }
            M get(const C* object) const { return object->*m; }
        };

        template <typename F>
        struct IsPure {
            static const bool value = false;
        };

        template <typename T>
        struct IsPure<Constant<T> > {
            static const bool value = true;
        };

        template <>
        struct IsPure<Argument> {
            static const bool value = true;
        };

        template <typename L, typename R, typename Action>
        struct IsPure<Binary<L, R, Action> > {
            static const bool value = IsPure<L>::value && IsPure<R>::value;
        };

        template <typename M, typename C, typename E>
        struct IsPure<Member<M, C, E> > {
            static const bool value = IsPure<E>::value;
        };

        template <typename F>
        struct IsPure<Not<F> > {
            static const bool value = IsPure<F>::value;
        };
    } // namespace internal

    template <typename F>
    struct Lambda {
        F f;

        template <typename A>
        struct Result {
            typedef typename F::template Result<A>::type type;
        };

        template <typename A>
        typename Result<A>::type operator()(const A& a) const {
            return f(a);
        }
    };

    namespace internal {
        template <typename F>
        struct IsPure<Lambda<F> > {
            static const bool value = IsPure<F>::value;
        };
    } // namespace internal

    template <typename T>
    struct AsFunctor {
        typedef internal::Constant<T> type;

        static type make(const T& value) {
            type constant = {value};
            return constant;
        }
    };

    template <typename F>
    struct AsFunctor<Lambda<F> > {
        typedef F type;

        static const F& make(const Lambda<F>& lambda) { return lambda.f; }
    };

    // the placeholder for the single lambda argument
    const Lambda<internal::Argument> _1 = Lambda<internal::Argument>();

    template <typename L, typename R, typename Action>
    Lambda<internal::Binary<typename AsFunctor<L>::type, typename AsFunctor<R>::type, Action> >
    binary(const L& l, const R& r) {
        Lambda<internal::Binary<typename AsFunctor<L>::type, typename AsFunctor<R>::type, Action> > lambda = {
            {AsFunctor<L>::make(l), AsFunctor<R>::make(r)}};
        return lambda;
    }

    template <typename F, typename T>
    Lambda<internal::Binary<F, internal::Constant<T>, internal::MinusAction> > operator-(const Lambda<F>& l,
                                                                                         const T& r) {
        return binary<Lambda<F>, T, internal::MinusAction>(l, r);
    }

    template <typename F, typename G>
    Lambda<internal::Binary<F, G, internal::MinusAction> > operator-(const Lambda<F>& l, const Lambda<G>& r) {
        return binary<Lambda<F>, Lambda<G>, internal::MinusAction>(l, r);
    }

    template <typename F, typename T>
    Lambda<internal::Binary<F, internal::Constant<T>, internal::DivideAction> > operator/(const Lambda<F>& l,
                                                                                          const T& r) {
        return binary<Lambda<F>, T, internal::DivideAction>(l, r);
    }

    template <typename F, typename T>
    Lambda<internal::Binary<F, internal::Constant<T>, internal::LessAction> > operator<(const Lambda<F>& l,
                                                                                        const T& r) {
        return binary<Lambda<F>, T, internal::LessAction>(l, r);
    }

    template <typename F, typename T>
    Lambda<internal::Binary<F, internal::Constant<T>, internal::GreaterAction> > operator>(const Lambda<F>& l,
                                                                                           const T& r) {
        return binary<Lambda<F>, T, internal::GreaterAction>(l, r);
    }

    template <typename F, typename T>
    Lambda<internal::Binary<F, internal::Constant<T>, internal::EqualAction> > operator==(const Lambda<F>& l,
                                                                                          const T& r) {
        return binary<Lambda<F>, T, internal::EqualAction>(l, r);
    }

    template <typename F>
    Lambda<internal::Not<F> > operator!(const Lambda<F>& l) {
        Lambda<internal::Not<F> > lambda = {{l.f}};
        return lambda;
    }

    template <typename F, typename G>
    Lambda<internal::Binary<F, G, internal::AndAction> > operator&&(const Lambda<F>& l, const Lambda<G>& r) {
        return binary<Lambda<F>, Lambda<G>, internal::AndAction>(l, r);
    }

    template <typename F, typename G>
    Lambda<internal::Binary<F, G, internal::OrAction> > operator||(const Lambda<F>& l, const Lambda<G>& r) {
        return binary<Lambda<F>, Lambda<G>, internal::OrAction>(l, r);
    }

    template <typename R, typename P1, typename E1>
    Lambda<internal::Call1<R, P1, typename AsFunctor<E1>::type> > bind(R (*f)(P1), const E1& e1) {
        Lambda<internal::Call1<R, P1, typename AsFunctor<E1>::type> > lambda = {{f, AsFunctor<E1>::make(e1)}};
        return lambda;
    }

    template <typename R, typename P1, typename P2, typename E1, typename E2>
    Lambda<internal::Call2<R, P1, P2, typename AsFunctor<E1>::type, typename AsFunctor<E2>::type> >
    bind(R (*f)(P1, P2), const E1& e1, const E2& e2) {
        Lambda<internal::Call2<R, P1, P2, typename AsFunctor<E1>::type, typename AsFunctor<E2>::type> >
            lambda = {{f, AsFunctor<E1>::make(e1), AsFunctor<E2>::make(e2)}};
        return lambda;
    }

    template <typename R, typename P1, typename P2, typename P3, typename P4, typename E1, typename E2,
              typename E3, typename E4>
    Lambda<internal::Call4<R, P1, P2, P3, P4, typename AsFunctor<E1>::type, typename AsFunctor<E2>::type,
                           typename AsFunctor<E3>::type, typename AsFunctor<E4>::type> >
    bind(R (*f)(P1, P2, P3, P4), const E1& e1, const E2& e2, const E3& e3, const E4& e4) {
        Lambda<internal::Call4<R, P1, P2, P3, P4, typename AsFunctor<E1>::type, typename AsFunctor<E2>::type,
                               typename AsFunctor<E3>::type, typename AsFunctor<E4>::type> >
            lambda = {{f, AsFunctor<E1>::make(e1), AsFunctor<E2>::make(e2), AsFunctor<E3>::make(e3),
                       AsFunctor<E4>::make(e4)}};
        return lambda;
    }

    template <typename M, typename C, typename E>
    Lambda<internal::Member<M, C, typename AsFunctor<E>::type> > bind(M C::* m, const E& e) {
        Lambda<internal::Member<M, C, typename AsFunctor<E>::type> > lambda = {{m, AsFunctor<E>::make(e)}};
        return lambda;
    }

    template <typename R, typename C>
    Lambda<internal::CallMember0<R, C> > bind(R (C::*f)(), C* object) {
        Lambda<internal::CallMember0<R, C> > lambda = {{f, object}};
        return lambda;
    }
}} // namespace pppp::utils
