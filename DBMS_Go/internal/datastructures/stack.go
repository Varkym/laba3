package datastructures

import (
	"encoding/binary"
	"errors"
	"io"
	"strings"
)

type Stack struct {
	data []string
}

func NewStack() *Stack {
	return &Stack{
		data: make([]string, 0),
	}
}

func (s *Stack) Push(value string) {
	s.data = append(s.data, value)
}

func (s *Stack) Pop() (string, error) {
	if len(s.data) == 0 {
		return "", errors.New("stack is empty")
	}
	lastIndex := len(s.data) - 1
	val := s.data[lastIndex]
	s.data = s.data[:lastIndex]
	return val, nil
}

func (s *Stack) Peek() (string, error) {
	if len(s.data) == 0 {
		return "", errors.New("stack is empty")
	}
	return s.data[len(s.data)-1], nil
}

func (s *Stack) Empty() bool {
	return len(s.data) == 0
}

func (s *Stack) Serialize() string {
	return strings.Join(s.data, " ")
}

func (s *Stack) Deserialize(str string) {
	s.data = make([]string, 0)
	if str == "" {
		return
	}
	parts := strings.Split(str, " ")
	for _, p := range parts {
		s.Push(p)
	}
}

func (s *Stack) SerializeBinary(w io.Writer) error {
	size := int64(len(s.data))
	if err := binary.Write(w, binary.LittleEndian, size); err != nil {
		return err
	}
	for _, str := range s.data {
		strLen := int64(len(str))
		if err := binary.Write(w, binary.LittleEndian, strLen); err != nil {
			return err
		}
		if _, err := w.Write([]byte(str)); err != nil {
			return err
		}
	}
	return nil
}

func (s *Stack) DeserializeBinary(r io.Reader) error {
	var size int64
	if err := binary.Read(r, binary.LittleEndian, &size); err != nil {
		return err
	}
	s.data = make([]string, 0, size)
	for i := int64(0); i < size; i++ {
		var strLen int64
		if err := binary.Read(r, binary.LittleEndian, &strLen); err != nil {
			return err
		}
		buf := make([]byte, strLen)
		if _, err := io.ReadFull(r, buf); err != nil {
			return err
		}
		s.data = append(s.data, string(buf))
	}
	return nil
}
