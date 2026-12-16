(set-logic QF_BV)
(assert (not (and true (= ((_ sign_extend 32) (_ bv31 32)) (_ bv31 64)))))
(check-sat)
