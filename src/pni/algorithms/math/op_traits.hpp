//
// (c) Copyright 2011 DESY, Eugen Wintersberger <eugen.wintersberger@desy.de>
//
// This file is part of libpninexus.
//
// libpninexus is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 2 of the License, or
// (at your option) any later version.
//
// libpninexus is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with libpninexus.  If not, see <http://www.gnu.org/licenses/>.
//
// ============================================================================
//
// Created on: Jul 25,2012
//     Author: Eugen Wintersberger <eugen.wintersberger@desy.de>
//
#pragma once

#include <pni/arrays/scalar.hpp>
#include <pni/error/exceptions.hpp>
#include <string>

namespace pni{
    
    //! 
    //! \ingroup mdim_array_internal_classes
    //! \brief operator reference trait
    //! 
    //! This trait determines which reference type to use for the operands
    //! of an expression template. While for standard containers an ordinary 
    //! expression can be used, scalars are stored by value as they are often 
    //! passed as temporaries. 
    //!
    //! \tparam OperatorT operator type
    //!
    template<typename OperatorT> 
    struct op_trait
    {
        //! reference type for the operand
        typedef OperatorT const& ref_type; 
    };

    //-------------------------------------------------------------------------
    //! 
    //! \ingroup mdim_array_internal_classes
    //! \brief  operator trait for scalars
    //! 
    //! This is a specialization of the operator trait for a scalar value. 
    //! For scalars the value instead of a reference will be stored. 
    //! 
    //! \tparam GeneralT data type of the scalar
    //!
    template<typename GeneralT> 
    struct op_trait<scalar<GeneralT> >
    {
        //! reference type for a scalar operand
        typedef scalar<GeneralT> ref_type;
    };

    template<typename StorageT,typename IndexMapT,typename InplaceArithmeticT>
    class mdarray;
    template<typename Operand1T,typename Operand2T> class add_op;
    template<typename Operand1T,typename Operand2T> class sub_op;
    template<typename Operand1T,typename Operand2T> class mult_op;
    template<typename Operand1T,typename Operand2T> class div_op;

    //-------------------------------------------------------------------------
    //!
    //! \ingroup mdim_array_internal_classes
    //! \brief operator trait for expression templates
    //!
    //! Arrays holding an expression, e.g. the result of a+b, are mostly
    //! temporaries and thus stored by value (they hold only references to
    //! their operands), e.g. in a+b+c.
    //!
#define PNINEXUS_EXPRESSION_OP_TRAIT(OPERATION) \
    template<typename Operand1T,typename Operand2T, \
             typename IndexMapT,typename InplaceArithmeticT> \
    struct op_trait<mdarray<OPERATION<Operand1T,Operand2T>,IndexMapT, \
                            InplaceArithmeticT>> \
    { \
        typedef mdarray<OPERATION<Operand1T,Operand2T>,IndexMapT, \
                        InplaceArithmeticT> ref_type; \
    };

    PNINEXUS_EXPRESSION_OP_TRAIT(add_op)
    PNINEXUS_EXPRESSION_OP_TRAIT(sub_op)
    PNINEXUS_EXPRESSION_OP_TRAIT(mult_op)
    PNINEXUS_EXPRESSION_OP_TRAIT(div_op)
#undef PNINEXUS_EXPRESSION_OP_TRAIT

    //-------------------------------------------------------------------------
    //!
    //! \ingroup mdim_array_internal_classes
    //! \brief check the sizes of the operands of an expression template
    //!
    //! \throws size_mismatch_error if two array operands differ in size
    //!
    template<typename Operand1T,typename Operand2T>
    void check_operand_sizes(const Operand1T &o1,const Operand2T &o2)
    {
        if(o1.size() != o2.size())
            throw size_mismatch_error(PNINEXUS_EXCEPTION_RECORD,
                    "The operands have different sizes ("+
                    std::to_string(o1.size())+" and "+
                    std::to_string(o2.size())+")!");
    }

    //! scalar operands match arrays of any size
    template<typename Operand1T,typename ScalarT>
    void check_operand_sizes(const Operand1T &,const scalar<ScalarT> &) {}

    //! scalar operands match arrays of any size
    template<typename ScalarT,typename Operand2T>
    void check_operand_sizes(const scalar<ScalarT> &,const Operand2T &) {}

    //! two scalar operands
    template<typename Scalar1T,typename Scalar2T>
    void check_operand_sizes(const scalar<Scalar1T> &,const scalar<Scalar2T> &)
    {}
   
    //-------------------------------------------------------------------------
    //! 
    //! \ingroup mdim_array_internal_classes
    //! \brief array trait for expression templates 
    //! 
    //! This trait determines the common index map and inplace arithmetic 
    //! implementation types to use for an expression template. 
    //! This is the default template where we assume that both operands are 
    //! array types.
    //! 
    //! \tparam Operand1T LHS operand type
    //! \tparam Operand2T RHS operand type
    //! 
    template<
             typename Operand1T,
             typename Operand2T
            > 
    struct array_trait
    {
        //! index map type
        typedef typename Operand1T::map_type map_type;
        //! inplace arithmetic type
        typedef typename Operand1T::inplace_arithmetic inplace_arithmetic;
    };

    //-------------------------------------------------------------------------
    //! 
    //! \ingroup mdim_array_internal_classes
    //! \brief array trait for expression templates 
    //! 
    //! This trait determines the common index map and inplace arithmetic 
    //! implementation types to use for an expression template. 
    //! This specialization assumes that the LHS is an array while the RHS 
    //! of the expression is a scalar.
    //! 
    //! \tparam Operand1T LHS operand type
    //! \tparam ScalarOperandT   data type of the RHS scalar operand
    //! 
    template<
             typename Operand1T,
             typename ScalarOperandT
            >
    struct array_trait<Operand1T,scalar<ScalarOperandT>>
    {
        //! index map type
        typedef typename Operand1T::map_type map_type;
        //! inplace arithmetic type
        typedef typename Operand1T::inplace_arithmetic inplace_arithmetic;
    };

    //-------------------------------------------------------------------------
    //! 
    //! \ingroup mdim_array_internal_classes
    //! \brief array trait for expression templates 
    //! 
    //! This trait determines the common index map and inplace arithmetic 
    //! implementation types to use for an expression template. 
    //! This specialization assumes that the LHS is a scalar while the RHS 
    //! of the expression is an array.
    //! 
    //! \tparam ScalarOperandT data type of the LHS scalar operand
    //! \tparam Operand1T RHS type
    //! 
    template<
             typename ScalarOperandT,
             typename Operand1T
            > 
    struct array_trait<scalar<ScalarOperandT>,Operand1T>
    {
        //! index map type
        typedef typename Operand1T::map_type map_type;
        //! inplace arithmetic type
        typedef typename Operand1T::inplace_arithmetic inplace_arithmetic;
    };

//end of namespace
}
