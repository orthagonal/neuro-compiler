(set-logic QF_BV)
(assert (not (and true (= ((_ sign_extend 32) (_ bv29 32)) (_ bv29 64)))))
(check-sat)
