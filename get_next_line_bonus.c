/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   get_next_line_bonus.c                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: wboulazz <wboulazz@student.1337.ma>        +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/30 12:13:23 by wboulazz          #+#    #+#             */
/*   Updated: 2026/11/30 12:13:26 by wboulazz         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "get_next_line_bonus.h"

static char	*get_line(char *str)
{
	int		i;
	char	*line;

	i = 0;
	if (!str)
		return (NULL);
	line = malloc(ft_strlen(str) + 2);
	if (!line)
		return (NULL);
	while (str[i] && str[i] != '\n')
	{
		line[i] = str[i];
		i++;
	}
	if (str[i] == '\n')
		line[i++] = '\n';
	line[i] = '\0';
	return (line);
}

static char	*ft_read_line(int fd, char *str)
{
	char	*buf;
	int		bytes;
	char	*tmp;

	buf = malloc(BUFFER_SIZE + 1);
	if (!buf)
		return (free(str), NULL);
	bytes = 1;
	while (bytes > 0 && !ft_strchr(str, '\n'))
	{
		bytes = read(fd, buf, BUFFER_SIZE);
		if (bytes < 0)
			return (free(buf), free(str), NULL);
		buf[bytes] = '\0';
		tmp = ft_strjoin(str, buf);
		free(str);
		str = tmp;
	}
	free(buf);
	return (str);
}

static char	*update_line(char *str)
{
	int		i;
	int		j;
	char	*new_line;

	if (!str)
		return (NULL);
	i = 0;
	while (str[i] && str[i] != '\n')
		i++;
	if (!str[i])
		return (free(str), NULL);
	new_line = malloc(ft_strlen(str) - i + 1);
	if (!new_line)
		return (free(str), NULL);
	i++;
	j = 0;
	while (str[i])
		new_line[j++] = str[i++];
	new_line[j] = '\0';
	free(str);
	return (new_line);
}

char	*get_next_line(int fd)
{
	static char	*read_line[MAX_FD];
	char		*line;

	if (fd < 0 || fd > MAX_FD || BUFFER_SIZE <= 0)
		return (NULL);
	read_line[fd] = ft_read_line(fd, read_line[fd]);
	if (!read_line[fd])
		return (NULL);
	if (!read_line[fd][0])
	{
		free(read_line[fd]);
		read_line[fd] = NULL;
		return (NULL);
	}
	line = get_line(read_line[fd]);
	read_line[fd] = update_line(read_line[fd]);
	return (line);
}
